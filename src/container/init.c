#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <unistd.h>
#include "container/container.h"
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
        fprintf(stderr, "[x] Failed init: missing " CNTR_BOOTSTRAP_SOCKFD_ENV);
        return -1;
    }

    err = parse_uintmax(val, 10, INT_MAX, (uintmax_t *)&tmpfd);
    if (err) {
        perror("[x] Failed init: failed to parse " CNTR_BOOTSTRAP_SOCKFD_ENV);
        return -1;
    }

    return tmpfd;
}

static int cntr_boot_config_read(int sockfd, cntr_config_t *config)
{
    char buf[CNTR_BOOTSTRAP_CONFIG_MAX_LEN];
    ssize_t nread;
    int err;

    nread = read(sockfd, buf, sizeof(buf));
    if (nread == -1) {
        perror("[x] Failed to read bootstrap config");
        return -1;
    }
    buf[nread] = '\0';

    err = cntr_config_parse(config, buf);
    if (err)
        return -1;

    return 0;
}

int cntr_init()
{
    cntr_config_t config;
    int sockfd;
    int err;

    sockfd = cntr_boot_sockfd_resolve();
    if (sockfd == -1)
        return -1;

    err = cntr_boot_config_read(sockfd, &config);
    if (err)
        return -1;

    cntr_config_destroy(&config);

    return 0;
}
