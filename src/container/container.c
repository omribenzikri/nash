#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <linux/limits.h>
#include <uuid/uuid.h>
#include <json-c/json_object.h>
#include <json-c/json_types.h>
#include <json-c/json_tokener.h>
#include <json-c/json_util.h>
#include "utils/json.h"
#include "utils/macros.h"
#include "container/creds.h"
#include "container/resources.h"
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

int cntr_config_serialize(cntr_config_t *config, char **out)
{
    const char *serialized;
    json_object *json;
    int ret = 0;

    json = cntr_config_to_json(config);
    if (json == NULL) {
        ret = -1;
        goto out;
    }

    serialized = json_object_to_json_string_ext(json, JSON_C_TO_STRING_NOSLASHESCAPE);
    if (serialized == NULL) {
        fprintf(stderr, "[x] Failed to serialize config\n");
        ret = -1;
        goto out_put_json;
    }

    *out = strdup(serialized);
    if (*out == NULL) {
        perror("[x] Failed to allocate serialized config");
        ret = -1;
        goto out_put_json;
    }

out_put_json:
    json_object_put(json);
out:
    return ret;
}

static int cntr_creds_from_json(json_object *root, cntr_creds_t *creds)
{
    int err;

    err = json_get_key_uint32(root, "uid", &creds->uid);
    if (err) {
        fprintf(stderr, "[x] Failed to parse creds.uid\n");
        return -1;
    }

    err = json_get_key_uint32(root, "gid", &creds->gid);
    if (err) {
        fprintf(stderr, "[x] Failed to parse creds.gid\n");
        return -1;
    }

    err = json_get_key_uint32_array(root, "sup_gids", &creds->sup_gids, &creds->sup_gids_len);
    if (err) {
        fprintf(stderr, "[x] Failed to parse creds.sup_gids\n");
        return -1;
    }

    return 0;
}

static int cntr_resources_from_json(json_object *root, cntr_resources_t *resources)
{
    uint32_t val;
    int err;

    err = json_get_key_uint32(root, "cpu_time", &val);
    if (err || val > 100) {
        fprintf(stderr, "[x] Failed to parse resources.cpu_time\n");
        return -1;
    }
    resources->cpu_time = (uint8_t)val;

    err = json_get_key_uint32(root, "procs", &resources->procs);
    if (err) {
        fprintf(stderr, "[x] Failed to parse resources.procs\n");
        return -1;
    }

    err = json_get_key_uint64(root, "memory_bytes", &resources->memory_bytes);
    if (err) {
        fprintf(stderr, "[x] Failed to parse resources.memory_bytes\n");
        return -1;
    }

    err = json_get_key_uint64(root, "memory_swap_bytes", &resources->memory_swap_bytes);
    if (err) {
        fprintf(stderr, "[x] Failed to parse resources.memory_swap_bytes\n");
        return -1;
    }

    return 0;
}

static int cntr_config_from_json(json_object *root, cntr_config_t *config)
{
    json_object *creds;
    json_object *resources;
    int err;

    err = json_get_key_string(root, "rootfs", &config->rootfs_path);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.rootfs\n");
        goto error;
    }

    err = json_get_key_string(root, "hostname", &config->hostname);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.hostname\n");
        goto error_free_rootfs_path;
    }

    err = json_get_key_string(root, "workdir", &config->workdir);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.workdir\n");
        goto error_free_hostname;
    }

    err = json_get_key_string_array(root, "exec", &config->exec, &config->exec_len);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.exec\n");
        goto error_free_workdir;
    }

    err = json_get_key_string_array(root, "env", &config->env, &config->env_len);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.env\n");
        goto error_free_exec;
    }

    err = json_object_object_get_typed(root, "creds", json_type_object, &creds);
    if (err || (err = cntr_creds_from_json(creds, &config->creds))) {
        fprintf(stderr, "[x] Failed to parse config.creds\n");
        goto error_free_env;
    }

    err = json_object_object_get_typed(root, "resources", json_type_object, &resources);
    if (err || (err = cntr_resources_from_json(resources, &config->resources))) {
        fprintf(stderr, "[x] Failed to parse config.resources\n");
        goto error_free_creds;
    }

    return 0;

error_free_creds:
    cntr_creds_destroy(&config->creds);
error_free_env:
    ARRAY_FREE_ITEMS(config->env);
error_free_exec:
    ARRAY_FREE_ITEMS(config->exec);
error_free_workdir:
    free(config->workdir);
error_free_hostname:
    free(config->hostname);
error_free_rootfs_path:
    free(config->rootfs_path);
error:
    return -1;
}

int cntr_config_parse(cntr_config_t *config, const char *in)
{
    json_object *json;
    enum json_tokener_error tkerr;
    int err;
    int ret = 0;

    json = json_tokener_parse_verbose(in, &tkerr);
    if (json == NULL) {
        fprintf(stderr, "[x] Failed to parse config: %s\n",
            json_tokener_error_desc(tkerr));
        ret = -1;
        goto out;
    }

    err = cntr_config_from_json(json, config);
    if (err) {
        fprintf(stderr, "[x] Failed to construct config\n");
        ret = -1;
        goto out_put_json;
    }

out_put_json:
    json_object_put(json);
out:
    return ret;
}

void cntr_config_destroy(cntr_config_t *config)
{
    cntr_creds_destroy(&config->creds);
    ARRAY_FREE_DEEP(config->env);
    ARRAY_FREE_DEEP(config->exec);
    free(config->workdir);
    free(config->hostname);
    free(config->rootfs_path);
}
