#ifndef _NASH_CONTAINER_CONTAINER_H
#define _NASH_CONTAINER_CONTAINER_H

#include <stdint.h>
#include <sys/types.h>
#include <uuid/uuid.h>
#include "utils/macros.h"
#include "container/creds.h"
#include "container/resources.h"

typedef struct {
    char *rootfs_path;
    char *hostname;
    char *workdir;
    ARRAY(char *, exec);
    ARRAY(char *, env);
    cntr_creds_t creds;
    cntr_resources_t resources;
} cntr_config_t;

typedef struct {
    uuid_t id;
    pid_t pid;
    uint64_t start_time;
    cntr_config_t config;
} cntr_t;

int cntr_dump(cntr_t *container, const char *filename);

int cntr_config_serialize(cntr_config_t *config, char **out);
int cntr_config_parse(cntr_config_t *config, const char *in);
void cntr_config_destroy(cntr_config_t *config);

#endif
