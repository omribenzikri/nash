#ifndef _NASH_UTILS_SYS_H
#define _NASH_UTILS_SYS_H

#include <stdint.h>
#include <sys/types.h>

int get_proc_start_time(pid_t pid, uint64_t *out);

#endif
