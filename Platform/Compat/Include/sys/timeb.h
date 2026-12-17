#pragma once
// Generals64 Android: bionic has no <sys/timeb.h>
#include <sys/time.h>
#include <time.h>
struct timeb { time_t time; unsigned short millitm; short timezone; short dstflag; };
struct _timeb { time_t time; unsigned short millitm; short timezone; short dstflag; };
static inline int ftime(struct timeb* tp) { struct timeval tv; gettimeofday(&tv, nullptr); tp->time = tv.tv_sec; tp->millitm = (unsigned short)(tv.tv_usec / 1000); tp->timezone = 0; tp->dstflag = 0; return 0; }
static inline void _ftime(struct _timeb* tp) { ftime((struct timeb*)tp); }
#define _timeb timeb
