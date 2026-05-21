#include "benchmark.h"
#include "smoothsort.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef __COSMOPOLITAN__
#define LIBC "cosmopolitan "
#elif defined(__GLIBC__)
#define LIBC "glibc "
#elif defined(__linux__)
#define LIBC "musl "
#endif

typedef void qsort_f(void *, size_t, size_t, cmpfun2);

int CompareInt(const void *a, const void *b) {
  const int *x = a;
  const int *y = b;
  if (*x < *y)
    return -1;
  if (*x > *y)
    return +1;
  return 0;
}

int CompareLong(const void *a, const void *b) {
  const long *x = a;
  const long *y = b;
  if (*x < *y)
    return -1;
  if (*x > *y)
    return +1;
  return 0;
}

uint64_t lemur64(void) {
  static unsigned __int128 s = 2131259787901769494;
  return (s *= 15750249268501108917ull) >> 64;
}

void benchmark_longs(qsort_f *qsort) {
  size_t i;
  size_t n = 10000;
  size_t b = n * sizeof(long);
  long *p1 = malloc(b);
  long *p2 = malloc(b);

  for (i = 0; i < n; ++i)
    p1[i] = i + ((lemur64() % 3) - 1);
  BENCHMARK(LIBC "qsort long nearly", 100, b,
            memcpy(p2, p1, n * sizeof(long));
            qsort(p2, n, sizeof(long), CompareLong));

  for (i = 0; i < n; ++i)
    p1[i] = n - i;
  BENCHMARK(LIBC "qsort long reverse", 100, b,
            memcpy(p2, p1, n * sizeof(long));
            qsort(p2, n, sizeof(long), CompareLong));

  for (i = 0; i < n; ++i)
    p1[i] = lemur64();
  BENCHMARK(LIBC "qsort long random", 100, b,
            memcpy(p2, p1, n * sizeof(long));
            qsort(p2, n, sizeof(long), CompareLong));

  for (i = 0; i < n / 2; ++i) {
    p1[i] = i;
    p1[n - i - 1] = i;
  }
  BENCHMARK(LIBC "qsort long 2n", 100, b,
            memcpy(p2, p1, n * sizeof(long));
            qsort(p2, n, sizeof(long), CompareLong));
}

void benchmark_ints(qsort_f *qsort) {
  size_t i;
  size_t n = 10000;
  size_t b = n * sizeof(int);
  int *p1 = malloc(b);
  int *p2 = malloc(b);

  for (i = 0; i < n; ++i)
    p1[i] = i + ((lemur64() % 3) - 1);
  BENCHMARK(LIBC "qsort int nearly", 100, b,
            memcpy(p2, p1, n * sizeof(int));
            qsort(p2, n, sizeof(int), CompareInt));

  for (i = 0; i < n; ++i)
    p1[i] = n - i;
  BENCHMARK(LIBC "qsort int reverse", 100, b,
            memcpy(p2, p1, n * sizeof(int));
            qsort(p2, n, sizeof(int), CompareInt));

  for (i = 0; i < n; ++i)
    p1[i] = lemur64();
  BENCHMARK(LIBC "qsort int random", 100, b,
            memcpy(p2, p1, n * sizeof(int));
            qsort(p2, n, sizeof(int), CompareInt));

  for (i = 0; i < n / 2; ++i) {
    p1[i] = i;
    p1[n - i - 1] = i;
  }
  BENCHMARK(LIBC "qsort int 2n", 100, b,
            memcpy(p2, p1, n * sizeof(int));
            qsort(p2, n, sizeof(int), CompareInt));
}

int main(int argc, char *argv[]) {
  /* benchmark_ints(qsort); */
  /* benchmark_longs(qsort); */
  benchmark_ints(SmoothSort);
  benchmark_longs(SmoothSort);
}

/*
cc -O2 -o bench bench.c && ./bench
    3.38 ns   295.45 M/s  40.00 K 100x glibc qsort int nearly
    4.30 ns   232.73 M/s  40.00 K 100x glibc qsort int reverse
   12.89 ns    77.59 M/s  40.00 K 100x glibc qsort int random
    3.96 ns   252.27 M/s  40.00 K 100x glibc qsort int 2n
    2.02 ns   495.77 M/s  80.00 K 100x glibc qsort long nearly
    2.11 ns   472.94 M/s  80.00 K 100x glibc qsort long reverse
    6.70 ns   149.27 M/s  80.00 K 100x glibc qsort long random
    2.14 ns   467.92 M/s  80.00 K 100x glibc qsort long 2n
cosmocc -O2 -o bench bench.c && ./bench
    4.19 ns   238.92 M/s  40.00 K 100x cosmopolitan qsort int nearly
    6.54 ns   152.85 M/s  40.00 K 100x cosmopolitan qsort int reverse
   11.59 ns    86.31 M/s  40.00 K 100x cosmopolitan qsort int random
    4.45 ns   224.64 M/s  40.00 K 100x cosmopolitan qsort int 2n
    2.77 ns   361.51 M/s  80.00 K 100x cosmopolitan qsort long nearly
    4.31 ns   231.82 M/s  80.00 K 100x cosmopolitan qsort long reverse
    6.55 ns   152.56 M/s  80.00 K 100x cosmopolitan qsort long random
/opt/gcc11/bin/x86_64-linux-musl-gcc -static -O2 -o bench bench.c && ./bench
    3.49 ns   286.43 M/s  40.00 K 100x musl qsort int nearly
   61.49 ns    16.26 M/s  40.00 K 100x musl qsort int reverse
   78.47 ns    12.74 M/s  40.00 K 100x musl qsort int random
   76.03 ns    13.15 M/s  40.00 K 100x musl qsort int 2n
    1.97 ns   508.07 M/s  80.00 K 100x musl qsort long nearly
   27.80 ns    35.97 M/s  80.00 K 100x musl qsort long reverse
   35.78 ns    27.95 M/s  80.00 K 100x musl qsort long random
   34.72 ns    28.80 M/s  80.00 K 100x musl qsort long 2n
cc -O2 -o bench bench.c && ./bench
    2.19 ns   457.65 M/s  40.00 K 100x smoothsort int nearly
   16.69 ns    59.92 M/s  40.00 K 100x smoothsort int reverse
   24.48 ns    40.85 M/s  40.00 K 100x smoothsort int random
   20.74 ns    48.20 M/s  40.00 K 100x smoothsort int 2n
    1.53 ns   652.02 M/s  80.00 K 100x smoothsort long nearly
   24.36 ns    41.05 M/s  80.00 K 100x smoothsort long reverse
   32.02 ns    31.23 M/s  80.00 K 100x smoothsort long random
   30.66 ns    32.61 M/s  80.00 K 100x smoothsort long 2n
improved (TODO: why doesn't int go faster?)
    2.15 ns   464.65 M/s  40.00 K 100x smoothsort int nearly
   14.56 ns    68.69 M/s  40.00 K 100x smoothsort int reverse
   21.77 ns    45.93 M/s  40.00 K 100x smoothsort int random
   18.32 ns    54.58 M/s  40.00 K 100x smoothsort int 2n
    1.19 ns   840.46 M/s  80.00 K 100x smoothsort long nearly
    9.51 ns   105.13 M/s  80.00 K 100x smoothsort long reverse
   14.05 ns    71.16 M/s  80.00 K 100x smoothsort long random
   12.02 ns    83.18 M/s  80.00 K 100x smoothsort long 2n



clang -O2 -o bench bench.c && ./bench (before)
    1.70 ns   586.75 M/s  40.00 K 100x glibc qsort int nearly
   22.41 ns    44.62 M/s  40.00 K 100x glibc qsort int reverse
   30.07 ns    33.26 M/s  40.00 K 100x glibc qsort int random
   26.93 ns    37.13 M/s  40.00 K 100x glibc qsort int 2n
    1.01 ns   991.21 M/s  80.00 K 100x glibc qsort long nearly
   13.16 ns    75.99 M/s  80.00 K 100x glibc qsort long reverse
   18.03 ns    55.47 M/s  80.00 K 100x glibc qsort long random
   16.20 ns    61.75 M/s  80.00 K 100x glibc qsort long 2n
clang -O2 -o bench bench.c && ./bench (after)
    1.71 ns   585.49 M/s  40.00 K 100x glibc qsort int nearly
   15.63 ns    63.98 M/s  40.00 K 100x glibc qsort int reverse
   22.50 ns    44.44 M/s  40.00 K 100x glibc qsort int random
   19.52 ns    51.22 M/s  40.00 K 100x glibc qsort int 2n
    0.97 ns     1.03 G/s  80.00 K 100x glibc qsort long nearly
    9.16 ns   109.15 M/s  80.00 K 100x glibc qsort long reverse
   12.73 ns    78.58 M/s  80.00 K 100x glibc qsort long random
   11.14 ns    89.78 M/s  80.00 K 100x glibc qsort long 2n

clang -Os -o bench bench.c && ./bench (before)
    2.13 ns   469.78 M/s  40.00 K 100x glibc qsort int nearly
   24.95 ns    40.07 M/s  40.00 K 100x glibc qsort int reverse
   32.69 ns    30.59 M/s  40.00 K 100x glibc qsort int random
   28.98 ns    34.51 M/s  40.00 K 100x glibc qsort int 2n
    1.20 ns   833.05 M/s  80.00 K 100x glibc qsort long nearly
   13.67 ns    73.13 M/s  80.00 K 100x glibc qsort long reverse
   18.19 ns    54.97 M/s  80.00 K 100x glibc qsort long random
   16.65 ns    60.07 M/s  80.00 K 100x glibc qsort long 2n
clang -Os -o bench bench.c && ./bench (after)
    2.06 ns   486.62 M/s  40.00 K 100x glibc qsort int nearly
   15.29 ns    65.41 M/s  40.00 K 100x glibc qsort int reverse
   22.58 ns    44.28 M/s  40.00 K 100x glibc qsort int random
   19.73 ns    50.69 M/s  40.00 K 100x glibc qsort int 2n
    1.14 ns   880.58 M/s  80.00 K 100x glibc qsort long nearly
    9.67 ns   103.46 M/s  80.00 K 100x glibc qsort long reverse
   13.67 ns    73.13 M/s  80.00 K 100x glibc qsort long random
   12.25 ns    81.61 M/s  80.00 K 100x glibc qsort long 2n

cc -Os -o bench bench.c && ./bench (before)
    3.90 ns   256.09 M/s  40.00 K 100x glibc qsort int nearly
   55.36 ns    18.06 M/s  40.00 K 100x glibc qsort int reverse
   69.97 ns    14.29 M/s  40.00 K 100x glibc qsort int random
   69.49 ns    14.39 M/s  40.00 K 100x glibc qsort int 2n
    2.11 ns   473.24 M/s  80.00 K 100x glibc qsort long nearly
   26.44 ns    37.83 M/s  80.00 K 100x glibc qsort long reverse
   34.37 ns    29.09 M/s  80.00 K 100x glibc qsort long random
   33.73 ns    29.65 M/s  80.00 K 100x glibc qsort long 2n
cc -Os -o bench bench.c && ./bench (after)
    3.55 ns   281.53 M/s  40.00 K 100x glibc qsort int nearly
   19.68 ns    50.82 M/s  40.00 K 100x glibc qsort int reverse
   26.82 ns    37.28 M/s  40.00 K 100x glibc qsort int random
   24.22 ns    41.28 M/s  40.00 K 100x glibc qsort int 2n
    1.77 ns   564.35 M/s  80.00 K 100x glibc qsort long nearly
   11.92 ns    83.92 M/s  80.00 K 100x glibc qsort long reverse
   15.92 ns    62.80 M/s  80.00 K 100x glibc qsort long random
   14.64 ns    68.29 M/s  80.00 K 100x glibc qsort long 2n

cc -mstringop-strategy=libcall -Os -o bench bench.c && ./bench (before)
    3.48 ns   287.34 M/s  40.00 K 100x glibc qsort int nearly
   29.57 ns    33.82 M/s  40.00 K 100x glibc qsort int reverse
   36.34 ns    27.52 M/s  40.00 K 100x glibc qsort int random
   34.06 ns    29.36 M/s  40.00 K 100x glibc qsort int 2n
    1.81 ns   552.30 M/s  80.00 K 100x glibc qsort long nearly
   16.05 ns    62.29 M/s  80.00 K 100x glibc qsort long reverse
   20.61 ns    48.53 M/s  80.00 K 100x glibc qsort long random
   19.28 ns    51.86 M/s  80.00 K 100x glibc qsort long 2n
cc -mstringop-strategy=libcall -Os -o bench bench.c && ./bench (after)
    3.29 ns   303.89 M/s  40.00 K 100x glibc qsort int nearly
   21.19 ns    47.18 M/s  40.00 K 100x glibc qsort int reverse
   28.93 ns    34.57 M/s  40.00 K 100x glibc qsort int random
   26.63 ns    37.56 M/s  40.00 K 100x glibc qsort int 2n
    1.77 ns   565.32 M/s  80.00 K 100x glibc qsort long nearly
   11.70 ns    85.46 M/s  80.00 K 100x glibc qsort long reverse
   15.72 ns    63.63 M/s  80.00 K 100x glibc qsort long random
   14.44 ns    69.27 M/s  80.00 K 100x glibc qsort long 2n

*/
