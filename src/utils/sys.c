#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <linux/limits.h>
#include "utils/sys.h"

static int get_starttime(pid_t pid, uint64_t *out)
{
    char path[PATH_MAX];
    FILE *stream;
    char buffer[4096];
    size_t nread;
    char *cursor;
    char *end;
    int ret = 0;

    snprintf(path, sizeof(path), "/proc/%d/stat", pid);

    stream = fopen(path, "r");
    if (stream == NULL) {
        ret = -1;
        goto out;
    }

    nread = fread(buffer, 1, sizeof(buffer) - 1, stream);
    if (nread == 0) {
        ret = -1;
        goto out_close_stream;
    }
    buffer[nread] = '\0';

    // Skip the comm field (which can contain spaces)
    cursor = strrchr(buffer, ')');
    if (cursor == NULL) {
        ret = -1;
        goto out_close_stream;
    }
    cursor += 3;

    // Skip fields 3..21
    for (int i = 0; i < 19; i++) {
        cursor = strchr(cursor, ' ');
        if (cursor == NULL) {
            ret = -1;
            goto out_close_stream;
        }
        cursor++;
    }

    *out = strtoull(cursor, &end, 10);
    if (end == cursor) {
        ret = -1;
        goto out_close_stream;
    }

out_close_stream:
    fclose(stream);
out:
    return ret;
}

static int get_btime(uint64_t *out)
{
    FILE *stream;
    char buffer[4096];
    uint64_t btime;
    int matched;
    int ret = 0;

    stream = fopen("/proc/stat", "r");
    if (stream == NULL) {
        ret = -1;
        goto out;
    }

    while (fgets(buffer, sizeof(buffer), stream) != NULL) {
        matched = sscanf(buffer, "btime %lu", &btime);
        if (matched == 1) {
            *out = btime;
            goto out_close_stream;
        }
    }

    ret = -1;

out_close_stream:
    fclose(stream);
out:
    return ret;
}

int get_proc_start_time(pid_t pid, uint64_t *out)
{
    uint64_t ticks;
    uint64_t btime;
    long hz;
    int err;

    err = get_starttime(pid, &ticks);
    if (err)
        return -1;

    err = get_btime(&btime);
    if (err)
        return -1;

    hz = sysconf(_SC_CLK_TCK);
    *out = (btime + (ticks / hz));

    return 0;
}
