/* sortbench.c — qsort/smoothsort microbenchmark across POD widths.
 *
 * One binary benchmarks every (width, pattern) pair for a single sort
 * implementation, chosen at compile time:
 *
 *   -DBENCH_IMPL=0                          native libc qsort()
 *   -DBENCH_IMPL=1 -DSMOOTHSORT_SPECIALIZE=0  smoothsort, switch removed (before)
 *   -DBENCH_IMPL=1 -DSMOOTHSORT_SPECIALIZE=1  smoothsort, switch present (after)
 *
 * Elements are WIDTH-byte blocks whose first 4 bytes hold an int key; only the
 * key is compared, so comparison cost is identical across widths and the only
 * thing that changes with WIDTH is how many bytes cycle() has to move.
 *
 * Output is machine readable, one line per measurement:
 *
 *   R,<width>,<pattern>,<ns_per_elem>,<melems_per_sec>
 *
 * The runbench.py driver compiles this many ways and aggregates the results.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include "cosmotime.h"

#if BENCH_IMPL == 1
#include "smoothsort.h"
#define SORT(b, n, w, c) SmoothSort((b), (n), (w), (c))
#else
#define SORT(b, n, w, c) qsort((b), (n), (w), (c))
#endif

#ifndef BENCH_N
#define BENCH_N 50000
#endif
#ifndef BENCH_ITERS
#define BENCH_ITERS 10
#endif

static uint64_t lemur64(void) {
  static unsigned __int128 s = 2131259787901769494ull;
  return (s *= 15750249268501108917ull) >> 64;
}

static int cmp_key(const void *a, const void *b) {
  int x = *(const int *)a;
  int y = *(const int *)b;
  return (x > y) - (x < y);
}

enum { NEARLY, REVERSE, RANDOM, TWON,
       SAWTOOTH, VALLEY, ALTERNATE, BITREV, LOWCARD, NPAT };
static const char *patname[NPAT] = {
    "nearly", "reverse", "random", "2n",
    "sawtooth", "valley", "alternate", "bitrev", "lowcard"};

static int genkey(int pat, size_t i, size_t n) {
  switch (pat) {
    case NEARLY:  return (int)(i + ((lemur64() % 3) - 1));
    case REVERSE: return (int)(n - i);
    case RANDOM:  return (int)lemur64();
    case TWON: {  /* tent: each value appears twice, peak in the middle */
      size_t j = i < n - i - 1 ? i : n - i - 1;
      return (int)j;
    }
    case SAWTOOTH: return (int)(i % 128);   /* many short ascending runs */
    case VALLEY: {  /* descending then ascending: forces deep sifts up front */
      size_t h = n / 2;
      return (int)(i < h ? h - i : i - h);
    }
    case ALTERNATE:  /* 0, n-1, 1, n-2, ...: every other insert is a new min */
      return (int)((i & 1) ? (n - 1 - (i >> 1)) : (i >> 1));
    case BITREV: {  /* bit-reversal permutation: maximally scattered */
      unsigned bits = 0;
      for (size_t m = n - 1; m; m >>= 1) bits++;
      unsigned x = (unsigned)i, r = 0;
      for (unsigned b = 0; b < bits; b++) { r = (r << 1) | (x & 1); x >>= 1; }
      return (int)r;
    }
    case LOWCARD: return (int)(lemur64() % 16);  /* many duplicate keys */
  }
  return 0;
}

/* Each element's padding bytes are a canary derived from BOTH its key and the
 * byte offset, so a sort that moves bytes correctly leaves every element
 * self-consistent.  A torn element (key from one element, padding from another)
 * or a misaligned/short copy in cycle() is then detectable per byte. */
static unsigned char canary(int key, size_t off) {
  return (unsigned char)((unsigned)key * 2654435761u + off * 0x9e + 0x7f);
}

#ifndef NO_VERIFY
/* Confirms the sort produced correct output: keys non-decreasing, every
 * element internally intact, and the key multiset preserved (a permutation of
 * the input).  Aborts loudly on any failure. */
static void verify(const unsigned char *sorted, const unsigned char *input,
                   size_t n, size_t w, const char *pat) {
  long long sum_in = 0, sum_out = 0;
  int prev = 0;
  for (size_t i = 0; i < n; ++i) {
    int kin, kout;
    memcpy(&kin, input + i * w, sizeof kin);
    memcpy(&kout, sorted + i * w, sizeof kout);
    sum_in += kin;
    sum_out += kout;
    if (i && kout < prev) {
      fprintf(stderr, "VERIFY FAIL width=%zu pattern=%s: out of order at %zu "
              "(%d < %d)\n", w, pat, i, kout, prev);
      abort();
    }
    prev = kout;
    for (size_t b = sizeof kout; b < w; ++b) {
      if (sorted[i * w + b] != canary(kout, b)) {
        fprintf(stderr, "VERIFY FAIL width=%zu pattern=%s: torn element at %zu "
                "byte %zu\n", w, pat, i, b);
        abort();
      }
    }
  }
  if (sum_in != sum_out) {
    fprintf(stderr, "VERIFY FAIL width=%zu pattern=%s: key multiset changed "
            "(%lld != %lld)\n", w, pat, sum_in, sum_out);
    abort();
  }
}
#endif

static const size_t default_widths[] = {4, 8, 9, 16, 32, 48, 64, 65};

int main(int argc, char **argv) {
  size_t n = BENCH_N;
  int iters = BENCH_ITERS;

  /* widths come from argv (single source of truth in runbench.py); if none
   * are given, fall back to the built-in list */
  size_t nwidth, widths[64];
  if (argc > 1) {
    nwidth = 0;
    for (int i = 1; i < argc && nwidth < 64; ++i)
      widths[nwidth++] = (size_t)strtoul(argv[i], NULL, 10);
  } else {
    nwidth = sizeof(default_widths) / sizeof(default_widths[0]);
    for (size_t i = 0; i < nwidth; ++i) widths[i] = default_widths[i];
  }

  size_t maxw = 0;
  for (size_t i = 0; i < nwidth; ++i)
    if (widths[i] > maxw) maxw = widths[i];

  unsigned char *p1 = malloc(n * maxw);
  unsigned char *p2 = malloc(n * maxw);
  if (!p1 || !p2) return 1;

  for (size_t wi = 0; wi < nwidth; ++wi) {
    size_t w = widths[wi];
    for (int pat = 0; pat < NPAT; ++pat) {
      size_t bytes = n * w;

      /* lay down the keys for this (width,pattern) */
      for (size_t i = 0; i < n; ++i) {
        int k = genkey(pat, i, n);
        unsigned char *e = p1 + i * w;
        memcpy(e, &k, sizeof k);
        for (size_t b = sizeof k; b < w; ++b) e[b] = canary(k, b);
      }

      /* baseline: just the per-iteration refill copy */
      struct timespec t0 = timespec_mono();
      for (int it = 0; it < iters; ++it) {
        asm volatile("" ::: "memory");
        memcpy(p2, p1, bytes);
        asm volatile("" : : "r"(p2) : "memory");
      }
      long ns_copy = timespec_tonanos(timespec_sub(timespec_mono(), t0));

      /* total: refill + sort */
      struct timespec t1 = timespec_mono();
      for (int it = 0; it < iters; ++it) {
        asm volatile("" ::: "memory");
        memcpy(p2, p1, bytes);
        SORT(p2, n, w, cmp_key);
        asm volatile("" : : "r"(p2) : "memory");
      }
      long ns_total = timespec_tonanos(timespec_sub(timespec_mono(), t1));

#ifndef NO_VERIFY
      /* p2 holds the result of the last sort above */
      verify(p2, p1, n, w, patname[pat]);
#endif

      double ns_sort = (double)(ns_total - ns_copy);
      if (ns_sort < 0) ns_sort = 0;
      double ns_per_elem = ns_sort / ((double)iters * n);
      double melems = ns_per_elem > 0 ? 1e3 / ns_per_elem : 0;

      printf("R,%zu,%s,%.4f,%.2f\n", w, patname[pat], ns_per_elem, melems);
      fflush(stdout);
    }
  }
  free(p1);
  free(p2);
  return 0;
}
