#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include "utils/string.h"
#include "container/filesystem.h"
#include "container/capabilities.h"
#include "container/creds.h"
#include "container/container.h"
#include "container/common.h"
#include "container/init.h"

static int cntr_exec(cntr_config_t *config)
{
    char *path;
    char **argv = NULL;
    char **envp = NULL;

    if (config->exec_len < 1) {
        fprintf(stderr, "[x] Failed to execute: no executable provided\n");
        goto error;
    }

    path = config->exec[0];

    argv = realloc(config->exec, (config->exec_len + 1) * sizeof(*argv));
    if (argv == NULL) {
        perror("[x] Failed to allocate argv");
        goto error;
    }
    argv[config->exec_len] = NULL;

    envp = realloc(config->env, (config->env_len + 1) * sizeof(*envp));
    if (envp == NULL) {
        perror("[x] Failed to allocate envp");
        goto error;
    }
    envp[config->env_len] = NULL;

    execve(path, argv, envp);
    perror("[x] Failed to execute container program");

error:
    free(argv);
    free(envp);
    return -1;
}

static int cntr_prep(cntr_config_t *config)
{
    int err;

    err = sethostname(config->hostname, strlen(config->hostname));
    if (err) {
        perror("[x] Failed to set container hostname");
        return -1;
    }

    err = cntr_pivot_root(config->rootfs_path, config->workdir) ||
          cntr_filesystem_init() ||
          cntr_caps_drop() ||
          cntr_creds_set(&config->creds);

    return err ? -1 : 0;
}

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

static int cntr_boot_config_read(int sockfd, cntr_config_t **out)
{
    cntr_config_t *config;
    char buf[CNTR_BOOTSTRAP_CONFIG_MAX_LEN];
    ssize_t nread;
    int err;

    config = cntr_config_new();
    if (config == NULL)
        goto error;

    nread = read(sockfd, buf, sizeof(buf) - 1);
    if (nread == -1) {
        perror("[x] Failed to read bootstrap config");
        goto error_free_config;
    }
    buf[nread] = '\0';

    err = cntr_config_parse(config, buf);
    if (err)
        goto error_free_config;

    *out = config;
    return 0;

error_free_config:
    cntr_config_free(config);
error:
    return -1;
}

int cntr_init()
{
    cntr_config_t *config;
    int sockfd;
    int err;
    int ret = 0;

    sockfd = cntr_boot_sockfd_resolve();
    if (sockfd == -1) {
        ret = -1;
        goto out;
    }

    err = cntr_boot_config_read(sockfd, &config);
    if (err) {
        ret = -1;
        goto out;
    }
    close(sockfd);

    err = cntr_prep(config);
    if (err) {
        ret = -1;
        goto out_config_destroy;
    }

    err = cntr_exec(config);
    if (err) {
        ret = -1;
        goto out_config_destroy;
    }

out_config_destroy:
    cntr_config_free(config);
out:
    return ret;
}
