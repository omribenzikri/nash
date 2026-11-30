#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <linux/limits.h>
#include <uuid/uuid.h>
#include <json-c/json_object.h>
#include <json-c/json_types.h>
#include <json-c/json_util.h>
#include "container/container.h"

static json_object *cntr_creds_to_json(cntr_creds_t *creds)
{
    json_object *root;
    json_object *sup_gids;

    sup_gids = json_object_new_array();
    for (size_t i = 0; i < creds->sup_gids_len; i++)
        json_object_array_add(sup_gids, json_object_new_uint64(creds->sup_gids[i]));

    root = json_object_new_object();
    json_object_object_add(root, "uid", json_object_new_uint64(creds->uid));
    json_object_object_add(root, "gid", json_object_new_uint64(creds->gid));
    json_object_object_add(root, "sup_gids", sup_gids);

    return root;
}

static json_object *cntr_resources_to_json(cntr_resources_t *resources)
{
    json_object *root;

    root = json_object_new_object();
    json_object_object_add(root, "cpu_time", json_object_new_int(resources->cpu_time));
    json_object_object_add(root, "procs", json_object_new_int(resources->procs));
    json_object_object_add(root, "memory_bytes", json_object_new_int64(resources->memory_bytes));
    json_object_object_add(root, "memory_swap_bytes", json_object_new_int64(resources->memory_swap_bytes));

    return root;
}

static json_object *cntr_config_to_json(cntr_config_t *config)
{
    json_object *root;
    json_object *exec;
    json_object *env;

    exec = json_object_new_array();
    for (size_t i = 0; i < config->exec_len; i++)
        json_object_array_add(exec, json_object_new_string(config->exec[i]));

    env = json_object_new_array();
    for (size_t i = 0; i < config->env_len; i++)
        json_object_array_add(env, json_object_new_string(config->env[i]));

    root = json_object_new_object();
    json_object_object_add(root, "rootfs", json_object_new_string(config->rootfs_path));
    json_object_object_add(root, "hostname", json_object_new_string(config->hostname));
    json_object_object_add(root, "workdir", json_object_new_string(config->workdir));
    json_object_object_add(root, "exec", exec);
    json_object_object_add(root, "env", env);
    json_object_object_add(root, "creds", cntr_creds_to_json(&config->creds));
    json_object_object_add(root, "resources", cntr_resources_to_json(&config->resources));

    return root;
}

static json_object *cntr_to_json(cntr_t *container)
{
    char uuid_string[UUID_STR_LEN];
    json_object *root;

    uuid_unparse_lower(container->id, uuid_string);

    root = json_object_new_object();
    json_object_object_add(root, "id", json_object_new_string(uuid_string));
    json_object_object_add(root, "pid", json_object_new_int(container->pid));
    json_object_object_add(root, "start_time", json_object_new_uint64(container->start_time));
    json_object_object_add(root, "config", cntr_config_to_json(&container->config));

    return root;
}

int cntr_dump(cntr_t *container, const char *filename)
{
    json_object *json;
    int err;

    json = cntr_to_json(container);

    err = json_object_to_file_ext(filename, json,
        JSON_C_TO_STRING_PRETTY | JSON_C_TO_STRING_SPACED | JSON_C_TO_STRING_NOSLASHESCAPE);
    if (err) {
        fprintf(stderr, "[x] Failed to dump state: %s",
            json_util_get_last_err());
        return -1;
    }

    return 0;
}

char *cntr_config_serialize(cntr_config_t *config)
{
    const char *serialized;
    char *copy;
    json_object *json;

    json = cntr_config_to_json(config);
    serialized = json_object_to_json_string_ext(json, JSON_C_TO_STRING_NOSLASHESCAPE);

    copy = strdup(serialized);
    if (copy == NULL) {
        perror("[x] Failed to allocate serialized config");
        return NULL;
    }

    return copy;
}
