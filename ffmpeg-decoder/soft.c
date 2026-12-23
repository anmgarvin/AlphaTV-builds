/* Software audio decoding for devices without their own decoder: compressed frame in, 16-bit stereo out. */
#include <jni.h>
#include <stdlib.h>
#include <string.h>
#include "libavcodec/avcodec.h"
#include "libavutil/channel_layout.h"
#include "libavutil/opt.h"
#include "libswresample/swresample.h"

typedef struct { AVCodecContext *c; AVFrame *f; AVPacket *p; SwrContext *s; int rate, fmt; AVChannelLayout in; } Soft;

static void soft_free(Soft *x) {
    if (!x) return;
    swr_free(&x->s); av_frame_free(&x->f); av_packet_free(&x->p); avcodec_free_context(&x->c); av_channel_layout_uninit(&x->in); free(x);
}
void *soft_open(const char *name, const uint8_t *extra, int extraLen, int rate, int channels) {
    const AVCodec *codec = avcodec_find_decoder_by_name(name);
    Soft *x = codec ? calloc(1, sizeof *x) : NULL;
    if (!x) return NULL;
    x->c = avcodec_alloc_context3(codec); x->f = av_frame_alloc(); x->p = av_packet_alloc();
    if (!x->c || !x->f || !x->p) { soft_free(x); return NULL; }
    if (extraLen > 0) {
        x->c->extradata = av_mallocz(extraLen + AV_INPUT_BUFFER_PADDING_SIZE);
        if (!x->c->extradata) { soft_free(x); return NULL; }
        memcpy(x->c->extradata, extra, extraLen); x->c->extradata_size = extraLen;
    }
    if (rate > 0) x->c->sample_rate = rate;
    if (channels > 0) av_channel_layout_default(&x->c->ch_layout, channels);
    if (avcodec_open2(x->c, codec, NULL) < 0) { soft_free(x); return NULL; }
    return x;
}
/* Bytes written, 0 if the decoder needs more, -1 if this frame was damaged (skip it), -2 if output doesn't fit. */
int soft_decode(void *h, const uint8_t *in, int size, uint8_t *out, int cap, int *rate) {
    Soft *x = h; int n = 0;
    if (av_new_packet(x->p, size) < 0) return -1;
    memcpy(x->p->data, in, size);
    int e = avcodec_send_packet(x->c, x->p);
    av_packet_unref(x->p);
    if (e < 0 && e != AVERROR(EAGAIN)) return -1;
    while (avcodec_receive_frame(x->c, x->f) >= 0) {
        AVFrame *f = x->f;
        if (!x->s || x->rate != f->sample_rate || x->fmt != f->format || av_channel_layout_compare(&x->in, &f->ch_layout)) {
            AVChannelLayout st = AV_CHANNEL_LAYOUT_STEREO;
            swr_free(&x->s);
            if (f->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC) { int k = f->ch_layout.nb_channels; av_channel_layout_uninit(&f->ch_layout); av_channel_layout_default(&f->ch_layout, k); }
            if (swr_alloc_set_opts2(&x->s, &st, AV_SAMPLE_FMT_S16, f->sample_rate, &f->ch_layout, f->format, f->sample_rate, 0, NULL) < 0 || swr_init(x->s) < 0) { swr_free(&x->s); av_frame_unref(f); return -1; }
            x->rate = f->sample_rate; x->fmt = f->format; av_channel_layout_copy(&x->in, &f->ch_layout);
        }
        if (n + f->nb_samples * 4 > cap) { av_frame_unref(f); return -2; }
        uint8_t *o[1] = { out + n };
        int s = swr_convert(x->s, o, f->nb_samples, (const uint8_t **) f->extended_data, f->nb_samples);
        av_frame_unref(f);
        if (s < 0) return -1;
        n += s * 4; *rate = x->rate;
    }
    return n;
}
void soft_flush(void *h) { avcodec_flush_buffers(((Soft *) h)->c); }
void soft_close(void *h) { soft_free(h); }

#define J(n) JNIEXPORT JNICALL Java_com_alphatv_app_SoftAudio_##n
jlong J(open)(JNIEnv *e, jclass k, jstring name, jbyteArray extra, jint rate, jint ch) {
    const char *n = (*e)->GetStringUTFChars(e, name, NULL); jint l = extra ? (*e)->GetArrayLength(e, extra) : 0; jbyte *b = l ? (*e)->GetByteArrayElements(e, extra, NULL) : NULL;
    void *h = soft_open(n, (uint8_t *) b, l, rate, ch);
    if (b) (*e)->ReleaseByteArrayElements(e, extra, b, JNI_ABORT);
    (*e)->ReleaseStringUTFChars(e, name, n);
    return (jlong) (intptr_t) h;
}
jint J(decode)(JNIEnv *e, jclass k, jlong h, jobject in, jint off, jint size, jobject out, jintArray rate) {
    uint8_t *i = (*e)->GetDirectBufferAddress(e, in), *o = (*e)->GetDirectBufferAddress(e, out); int r = 0;
    if (!i || !o) return -1;
    int n = soft_decode((void *) (intptr_t) h, i + off, size, o, (int) (*e)->GetDirectBufferCapacity(e, out), &r);
    if (n > 0) { jint v = r; (*e)->SetIntArrayRegion(e, rate, 0, 1, &v); }
    return n;
}
void J(flush)(JNIEnv *e, jclass k, jlong h) { soft_flush((void *) (intptr_t) h); }
void J(close)(JNIEnv *e, jclass k, jlong h) { soft_close((void *) (intptr_t) h); }
