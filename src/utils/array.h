#ifndef _NASH_UTILS_ARRAY_H
#define _NASH_UTILS_ARRAY_H

#include <stddef.h>

#define CLONE_ARRAY(buf, n) clone_array(buf, n, sizeof(*buf));

void *clone_array(void *buf, size_t n, size_t size);
char **clone_string_array(char **buf, size_t n);

#endif
