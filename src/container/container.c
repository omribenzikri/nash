#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>
#include <assert.h>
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
    int err;

    root = json_object_new_object();
    if (root == NULL) {
        fprintf(stderr, "[x] Failed to allocate creds JSON object\n");
        goto error;
    }

    err = json_add_uint32(root, "uid", creds->uid);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize creds.uid\n");
        goto error_put_root;
    }

    err = json_add_uint32(root, "gid", creds->gid);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize creds.gid\n");
        goto error_put_root;
    }

    err = json_add_uint32_array(root, "sup_gids", creds->sup_gids, creds->sup_gids_len);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize creds.sup_gids\n");
        goto error_put_root;
    }

    return root;

error_put_root:
    json_object_put(root);
error:
    return NULL;
}

static json_object *cntr_resources_to_json(cntr_resources_t *resources)
{
    json_object *root;
    int err;

    root = json_object_new_object();
    if (root == NULL) {
        fprintf(stderr, "[x] Failed to allocate resources JSON object\n");
        goto error;
    }

    err = json_add_uint32(root, "cpu_time", resources->cpu_time);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize resources.cpu_time\n");
        goto error_put_root;
    }

    err = json_add_uint32(root, "procs", resources->procs);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize resources.procs\n");
        goto error_put_root;
    }

    err = json_add_uint64(root, "memory_bytes", resources->memory_bytes);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize resources.memory_bytes\n");
        goto error_put_root;
    }

    err = json_add_uint64(root, "memory_swap_bytes", resources->memory_swap_bytes);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize resources.memory_swap_bytes\n");
        goto error_put_root;
    }

    return root;

error_put_root:
    json_object_put(root);
error:
    return NULL;
}

static json_object *cntr_config_to_json(cntr_config_t *config)
{
    json_object *root;
    json_object *obj;
    int err;

    root = json_object_new_object();
    if (root == NULL) {
        fprintf(stderr, "[x] Failed to allocate config JSON object\n");
        goto error;
    }

    err = json_add_string(root, "rootfs", config->rootfs_path);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize config.rootfs\n");
        goto error_put_root;
    }

    err = json_add_string(root, "hostname", config->hostname);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize config.hostname\n");
        goto error_put_root;
    }

    err = json_add_string(root, "workdir", config->workdir);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize config.workdir\n");
        goto error_put_root;
    }

    err = json_add_string_array(root, "exec", config->exec, config->exec_len);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize config.exec\n");
        goto error_put_root;
    }

    err = json_add_string_array(root, "env", config->env, config->env_len);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize config.env\n");
        goto error_put_root;
    }

    obj = cntr_creds_to_json(&config->creds);
    if (obj == NULL || (err = json_add_object(root, "creds", obj))) {
        fprintf(stderr, "[x] Failed to serialize config.creds\n");
        json_object_put(obj);
        goto error_put_root;
    }

    obj = cntr_resources_to_json(&config->resources);
    if (obj == NULL || (err = json_add_object(root, "resources", obj))) {
        fprintf(stderr, "[x] Failed to serialize config.resources\n");
        json_object_put(obj);
        goto error_put_root;
    }

    return root;

error_put_root:
    json_object_put(root);
error:
    return NULL;
}

static json_object *cntr_to_json(cntr_t *container)
{
    json_object *root;
    json_object *obj;
    char uuid_string[UUID_STR_LEN];
    int err;

    uuid_unparse_lower(container->id, uuid_string);
    assert(container->pid >= 0);

    root = json_object_new_object();
    if (root == NULL) {
        fprintf(stderr, "[x] Failed to allocate container JSON object\n");
        goto error;
    }

    err = json_add_string(root, "id", uuid_string);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize container.id\n");
        goto error_put_root;
    }

    err = json_add_uint32(root, "pid", container->pid);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize container.pid\n");
        goto error_put_root;
    }

    err = json_add_uint64(root, "start_time", container->start_time);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize container.start_time\n");
        goto error_put_root;
    }

    obj = cntr_config_to_json(&container->config);
    if (obj == NULL || (err = json_add_object(root, "config", obj))) {
        fprintf(stderr, "[x] Failed to serialize container.config\n");
        json_object_put(obj);
        goto error_put_root;
    }

    return root;

error_put_root:
    json_object_put(root);
error:
    return NULL;
}

int cntr_dump(cntr_t *container, const char *filename)
{
    json_object *json;
    int err;
    int ret = 0;

    json = cntr_to_json(container);
    if (json == NULL) {
        ret = -1;
        goto out;
    }

    err = json_object_to_file_ext(filename, json, JSON_PRETTY_FORMAT);
    if (err) {
        fprintf(stderr, "[x] Failed to dump state: %s",
            json_util_get_last_err());
        ret = -1;
        goto out_put_json;
    }

out_put_json:
    json_object_put(json);
out:
    return ret;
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

    serialized = json_object_to_json_string_ext(json, JSON_COMPACT_FORMAT);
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

    err = json_get_uint32(root, "uid", &creds->uid);
    if (err) {
        fprintf(stderr, "[x] Failed to parse creds.uid\n");
        return -1;
    }

    err = json_get_uint32(root, "gid", &creds->gid);
    if (err) {
        fprintf(stderr, "[x] Failed to parse creds.gid\n");
        return -1;
    }

    err = json_get_uint32_array(root, "sup_gids", &creds->sup_gids, &creds->sup_gids_len);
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

    err = json_get_uint32(root, "cpu_time", &val);
    if (err || val > 100) {
        fprintf(stderr, "[x] Failed to parse resources.cpu_time\n");
        return -1;
    }
    resources->cpu_time = (uint8_t)val;

    err = json_get_uint32(root, "procs", &resources->procs);
    if (err) {
        fprintf(stderr, "[x] Failed to parse resources.procs\n");
        return -1;
    }

    err = json_get_uint64(root, "memory_bytes", &resources->memory_bytes);
    if (err) {
        fprintf(stderr, "[x] Failed to parse resources.memory_bytes\n");
        return -1;
    }

    err = json_get_uint64(root, "memory_swap_bytes", &resources->memory_swap_bytes);
    if (err) {
        fprintf(stderr, "[x] Failed to parse resources.memory_swap_bytes\n");
        return -1;
    }

    return 0;
}

static int cntr_config_from_json(json_object *root, cntr_config_t *config)
{
    json_object *obj;
    int err;

    err = json_get_string(root, "rootfs", &config->rootfs_path);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.rootfs\n");
        goto error;
    }

    err = json_get_string(root, "hostname", &config->hostname);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.hostname\n");
        goto error_free_rootfs_path;
    }

    err = json_get_string(root, "workdir", &config->workdir);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.workdir\n");
        goto error_free_hostname;
    }

    err = json_get_string_array(root, "exec", &config->exec, &config->exec_len);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.exec\n");
        goto error_free_workdir;
    }

    err = json_get_string_array(root, "env", &config->env, &config->env_len);
    if (err) {
        fprintf(stderr, "[x] Failed to parse config.env\n");
        goto error_free_exec;
    }

    err = json_get_object(root, "creds", &obj);
    if (err || (err = cntr_creds_from_json(obj, &config->creds))) {
        fprintf(stderr, "[x] Failed to parse config.creds\n");
        goto error_free_env;
    }

    err = json_get_object(root, "resources", &obj);
    if (err || (err = cntr_resources_from_json(obj, &config->resources))) {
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
