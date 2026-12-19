#ifndef _NASH_CONTAINER_LIFECYCLE_H
#define _NASH_CONTAINER_LIFECYCLE_H

#include <sys/types.h>
#include <uuid/uuid.h>
#include "container/container.h"

int cntr_create(uuid_t id, cntr_config_t *config);
int cntr_inspect(uuid_t id, cntr_t **out);
int cntr_delete(uuid_t id);

#endif
