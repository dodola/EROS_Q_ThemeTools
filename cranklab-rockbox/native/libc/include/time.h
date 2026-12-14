#ifndef CRANKLAB_NEWLIB_TIME_H
#define CRANKLAB_NEWLIB_TIME_H

#include_next <time.h>

/* The bare-metal Newlib headers omit this declaration without POSIX timers. */
int clock_gettime(clockid_t clock_id, struct timespec *time);

#endif
