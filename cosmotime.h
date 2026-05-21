#ifndef COSMOTIME_H_
#define COSMOTIME_H_
#include <stdint.h>
#include <time.h>
#include "jtckdint.h"

#define timespec_max  ((struct timespec){0x7fffffffffffffff, 999999999})
#define timespec_zero ((struct timespec){0})

/**
 * Adds two nanosecond timestamps.
 */
static inline struct timespec timespec_add(struct timespec x, struct timespec y) {
  x.tv_sec += y.tv_sec;
  x.tv_nsec += y.tv_nsec;
  if (x.tv_nsec >= 1000000000) {
    x.tv_nsec -= 1000000000;
    x.tv_sec += 1;
  }
  return x;
}

/**
 * Compares nanosecond timestamps.
 *
 * @return 0 if equal, -1 if `a < b`, or +1 if `a > b`
 */
static inline int timespec_cmp(struct timespec a, struct timespec b) {
  int cmp;
  if (!(cmp = (a.tv_sec > b.tv_sec) - (a.tv_sec < b.tv_sec))) {
    cmp = (a.tv_nsec > b.tv_nsec) - (a.tv_nsec < b.tv_nsec);
  }
  return cmp;
}

/**
 * Converts timespec interval from microseconds.
 */
static inline struct timespec timespec_frommicros(int64_t x) {
  struct timespec ts;
  ts.tv_sec = x / 1000000;
  ts.tv_nsec = x % 1000000 * 1000;
  return ts;
}

/**
 * Converts timespec interval from milliseconds.
 */
static inline struct timespec timespec_frommillis(int64_t x) {
  struct timespec ts;
  if (x >= 0) {
    ts.tv_sec = x / 1000;
    ts.tv_nsec = x % 1000 * 1000000;
  } else {
    ts = timespec_max;
  }
  return ts;
}

/**
 * Converts timespec interval from nanoseconds.
 */
static inline struct timespec timespec_fromnanos(int64_t x) {
  struct timespec ts;
  ts.tv_sec = x / 1000000000;
  ts.tv_nsec = x % 1000000000;
  return ts;
}

/**
 * Subtracts two nanosecond timestamps.
 */
static inline struct timespec timespec_sub(struct timespec a, struct timespec b) {
  a.tv_sec -= b.tv_sec;
  if (a.tv_nsec < b.tv_nsec) {
    a.tv_nsec += 1000000000;
    a.tv_sec--;
  }
  a.tv_nsec -= b.tv_nsec;
  return a;
}

/**
 * Subtracts two nanosecond timestamps.
 *
 * Unlike `timespec_sub()` this function will return zero if `x < y`.
 */
static inline struct timespec timespec_subz(struct timespec x, struct timespec y) {
  if (timespec_cmp(x, y) > 0) {
    return timespec_sub(x, y);
  } else {
    return timespec_zero;
  }
}

/**
 * Reduces `ts` from 1e-9 to 1e-6 granularity w/ ceil rounding.
 *
 * This function uses ceiling rounding. For example, if `ts` is one
 * nanosecond, then one microsecond will be returned. Ceil rounding
 * is needed by many interfaces, e.g. setitimer(), because the zero
 * timestamp has a special meaning.
 *
 * This function also detects overflow in which case `INT64_MAX` or
 * `INT64_MIN` may be returned. The `errno` variable isn't changed.
 *
 * @return 64-bit scalar holding microseconds since epoch
 * @see timespec_totimeval()
 */
static inline int64_t timespec_tomicros(struct timespec ts) {
  int64_t us;
  // reduce precision from nanos to micros
  if (ts.tv_nsec <= 999999000) {
    ts.tv_nsec = (ts.tv_nsec + 999) / 1000;
  } else {
    ts.tv_nsec = 0;
    if (ts.tv_sec < INT64_MAX) {
      ts.tv_sec += 1;
    }
  }
  // convert to scalar result
  if (!ckd_mul(&us, ts.tv_sec, 1000000ul) && !ckd_add(&us, us, ts.tv_nsec)) {
    return us;
  } else if (ts.tv_sec < 0) {
    return INT64_MIN;
  } else {
    return INT64_MAX;
  }
}

/**
 * Reduces `ts` from 1e-9 to 1e-3 granularity w/ ceil rounding.
 *
 * This function uses ceiling rounding. For example, if `ts` is one
 * nanosecond, then one millisecond will be returned. Ceil rounding
 * is needed by many interfaces, e.g. setitimer(), because the zero
 * timestamp has a special meaning.
 *
 * This function also detects overflow in which case `INT64_MAX` or
 * `INT64_MIN` may be returned. The `errno` variable isn't changed.
 *
 * @return 64-bit scalar milliseconds since epoch
 */
static inline int64_t timespec_tomillis(struct timespec ts) {
  int64_t ms;
  // reduce precision from nanos to millis
  if (ts.tv_nsec <= 999000000) {
    ts.tv_nsec = (ts.tv_nsec + 999999) / 1000000;
  } else {
    ts.tv_nsec = 0;
    if (ts.tv_sec < INT64_MAX) {
      ts.tv_sec += 1;
    }
  }
  // convert to scalar result
  if (!ckd_mul(&ms, ts.tv_sec, 1000ul) && !ckd_add(&ms, ms, ts.tv_nsec)) {
    return ms;
  } else if (ts.tv_sec < 0) {
    return INT64_MIN;
  } else {
    return INT64_MAX;
  }
}

/**
 * Converts timespec to scalar.
 *
 * This returns the absolute number of nanoseconds in a timespec. If
 * overflow happens, then `INT64_MAX` or `INT64_MIN` is returned. The
 * `errno` variable isn't changed.
 *
 * @return 64-bit integer holding nanoseconds since epoch
 */
static inline int64_t timespec_tonanos(struct timespec x) {
  int64_t ns;
  if (!ckd_mul(&ns, x.tv_sec, 1000000000ul) && !ckd_add(&ns, ns, x.tv_nsec)) {
    return ns;
  } else if (x.tv_sec < 0) {
    return INT64_MIN;
  } else {
    return INT64_MAX;
  }
}

/**
 * Returns current monotonic time.
 *
 * This function uses a `CLOCK_MONOTONIC` clock and never fails.
 *
 * @see timespec_real()
 */
static inline struct timespec timespec_mono(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts;
}

/**
 * Returns current time.
 *
 * This function uses a `CLOCK_REALTIME` clock and never fails. Unlike
 * clock_gettime() or timespec_real() this interface avoids the use of
 * pointers which lets time handling code become more elegant.
 *
 * @see timespec_mono()
 */
static inline struct timespec timespec_real(void) {
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  return ts;
}

static inline struct timespec timespec_fromseconds(int64_t __x) {
  return (struct timespec){__x};
}

static inline int timespec_iszero(struct timespec __ts) {
  return !(__ts.tv_sec | __ts.tv_nsec);
}

static inline int timespec_isvalid(struct timespec __ts) {
  return __ts.tv_sec >= 0 && __ts.tv_nsec + 0ull < 1000000000ull;
}

#endif /* COSMOTIME_H_ */
