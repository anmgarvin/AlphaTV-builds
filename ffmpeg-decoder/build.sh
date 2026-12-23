#!/bin/bash
# Builds libalphaaudio.so (FFmpeg 6.1.1 audio decoders, LGPL 2.1, unmodified) for Android. Needs: pip install ziglang, and the FFmpeg source.
# Usage: native/build.sh <ffmpeg source folder>
set -e
HERE=$(cd "$(dirname "$0")"; pwd); SRC=$(cd "$1"; pwd); W=${WORK:-/tmp/ffbuild}; JNI="-I$HERE/jni"
mkdir -p $HERE/jni; cp $(dirname $(dirname $(readlink -f $(which javac))))/include/{jni.h,linux/jni_md.h} $HERE/jni/
CODECS=ac3,eac3,mp3,mp2,mp1,aac,dca,truehd,mlp
one() { # name  zig target  arch  cpu flags
  D=$W/$1; mkdir -p $D; printf '#!/bin/sh\nexec python3 -m ziglang cc -target %s %s "$@"\n' "$2" "$4" > $D/cc; printf '#!/bin/sh\nexec python3 -m ziglang ar "$@"\n' > $D/ar; printf '#!/bin/sh\nexec python3 -m ziglang ranlib "$@"\n' > $D/ranlib; chmod +x $D/cc $D/ar $D/ranlib
  (cd $D && $SRC/configure --cc=$D/cc --ar=$D/ar --ranlib=$D/ranlib --ld=$D/cc --enable-cross-compile --target-os=linux --arch=$3 --disable-everything --disable-programs --disable-doc --disable-avformat --disable-avdevice --disable-avfilter --disable-swscale --disable-postproc --disable-network --disable-autodetect --disable-pthreads --disable-asm --disable-debug --disable-iconv --enable-pic --enable-small --disable-runtime-cpudetect --enable-swresample --enable-decoder=$CODECS --extra-cflags="-O2 -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-stack-protector -fno-sanitize=all" > conf.log && make -j$(nproc) > make.log 2>&1)
}
one arm64-v8a aarch64-linux-musl aarch64 ""
one armeabi-v7a arm-linux-musleabi arm "-mcpu=generic+v7a+neon -mfloat-abi=softfp"
link() { # name  zig target  flags  libc folder
  D=$W/$1; O=$HERE/../app/src/main/jniLibs/$1; mkdir -p $O $D/stub
  I="-I$SRC -I$D $JNI"
  python3 -m ziglang cc -target $2 $3 -O2 -fPIC -fvisibility=hidden -fno-sanitize=all -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables $I -c $HERE/soft.c -o $D/soft.o
  python3 -m ziglang cc -target $2 $3 -O2 -fPIC -c $HERE/bionic.c -o $D/bionic.o
  # Empty stand-ins for Android's own libc and libm, listing exactly the functions we use; bionic.txt is checked against Android 6
  sed 's/^/void /;s/$/(void){}/' $HERE/bionic.txt | grep -v -E ' (stderr)\(' > $D/stub/c.c; echo 'void *stderr;' >> $D/stub/c.c
  python3 -m ziglang cc -target $2 $3 -w -fno-builtin -nostdlib -shared -Wl,-soname,libc.so -o $D/stub/libc.so $D/stub/c.c
  echo > $D/stub/m.c; python3 -m ziglang cc -target $2 $3 -nostdlib -shared -Wl,-soname,libm.so -o $D/stub/libm.so $D/stub/m.c
  # compiler support routines (integer division and so on), linked in rather than expected from the device
  echo 'pub fn unused() void {}' > $D/stub/e.zig; (cd $D/stub && python3 -m ziglang build-lib e.zig -static -fcompiler-rt -fPIC -O ReleaseSmall -target $2 $4 --name rt)
  python3 -m ziglang cc -target $2 $3 -nostdlib -shared -s -Wl,-soname,libalphaaudio.so -Wl,-z,max-page-size=16384 -Wl,--hash-style=both -Wl,--gc-sections -Wl,--no-undefined -Wl,--version-script=$HERE/exports.map -o $O/libalphaaudio.so $D/soft.o $D/bionic.o $D/libavcodec/libavcodec.a $D/libswresample/libswresample.a $D/libavutil/libavutil.a -Wl,--no-as-needed $D/stub/libc.so $D/stub/libm.so $D/stub/librt.a
}
link arm64-v8a aarch64-linux-musl "" ""
link armeabi-v7a arm-linux-musleabi "-mcpu=generic+v7a+neon -mfloat-abi=softfp" "-mcpu=generic+v7a"
