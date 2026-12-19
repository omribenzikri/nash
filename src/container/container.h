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
    cntr_config_t *config;
    char *workdir_path;
} cntr_t;

cntr_config_t *cntr_config_new(void);
cntr_config_t *cntr_config_clone(cntr_config_t *config);
void cntr_config_free(cntr_config_t *config);
int cntr_config_parse(cntr_config_t *config, const char *str);
int cntr_config_serialize(cntr_config_t *config, char **out);

cntr_t *cntr_new(uuid_t id);
cntr_t *cntr_load(uuid_t id);
void cntr_free(cntr_t *container);
int cntr_restore(cntr_t *container);
int cntr_save(cntr_t *container);

#endif
