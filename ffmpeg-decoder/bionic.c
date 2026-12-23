/* Bridges names that differ between the build headers (musl) and Android's C library. */
#include <stddef.h>
#define H __attribute__((visibility("hidden")))
int *__errno(void); void abort(void);
H int *__errno_location(void) { return __errno(); }
H _Noreturn void __assert_fail(const char *a, const char *b, int c, const char *d) { abort(); }
__attribute__((no_builtin)) H int bcmp(const void *a, const void *b, size_t n) { const volatile unsigned char *x = a, *y = b; while (n--) if (*x++ != *y++) return 1; return 0; }
H int __sched_cpucount(size_t n, const void *s) { return 1; }
#ifdef __arm__
/* Clock helpers FFmpeg links in but audio decoding never calls */
H int __clock_gettime64(int c, void *t) { return -1; }
H int __gettimeofday_time64(void *t, void *z) { return -1; }
H int __nanosleep_time64(const void *a, void *b) { return -1; }
H void *__gmtime64_r(const void *a, void *b) { return NULL; }
H void *__localtime64_r(const void *a, void *b) { return NULL; }
H long long __mktime64(void *t) { return -1; }
#endif
