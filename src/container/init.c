#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <unistd.h>
#include "utils/string.h"
#include "container/common.h"
#include "container/init.h"

static int cntr_boot_sockfd_resolve()
{
    char *val;
    uintmax_t tmpfd;
    int err;

    val = getenv(CNTR_BOOTSTRAP_SOCKFD_ENV);
    if (val == NULL) {
        fprintf(stderr, "[x] Failed init: missing %s\n", CNTR_BOOTSTRAP_SOCKFD_ENV);
        return -1;
    }

    err = parse_uintmax(val, 10, INT_MAX, (uintmax_t *)&tmpfd);
    if (err) {
        perror("[x] Failed init: failed to parse " CNTR_BOOTSTRAP_SOCKFD_ENV);
        return -1;
    }

    return tmpfd;
}

int cntr_init()
{
    int sockfd;

    sockfd = cntr_boot_sockfd_resolve();
    if (sockfd == -1)
        return -1;

    return 0;
}
