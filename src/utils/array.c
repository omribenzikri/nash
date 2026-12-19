#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "utils/array.h"

void *clone_array(void *buf, size_t n, size_t size)
{
    void *copy;

    copy = calloc(n + 1, size);
    if (copy == NULL)
        return NULL;

    if (n > 0)
        memcpy(copy, buf, n * size);

    return copy;
}

char **clone_string_array(char **buf, size_t n)
{
    char **copy;
    size_t idx;

    copy = calloc(n + 1, sizeof(*copy));
    if (copy == NULL)
        goto error;

    for (idx = 0; idx < n; idx++) {
        copy[idx] = strdup(buf[idx]);
        if (copy[idx] == NULL) {
            goto error_free_copy;
        }
    }

    return copy;

error_free_copy:
    while (idx > 0)
        free(copy[--idx]);
    free(copy);
error:
    return NULL;
}
