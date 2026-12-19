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
#include "utils/array.h"
#include "utils/json.h"
#include "utils/macros.h"
#include "container/settings.h"
#include "container/creds.h"
#include "container/resources.h"
#include "container/container.h"

static char *cntr_workdir_path_alloc(uuid_t id)
{
    const char *workspace_path;
    char uuid_string[UUID_STR_LEN];
    char *ptr;
    int len;

    uuid_unparse_lower(id, uuid_string);

    workspace_path = cntr_settings_workspace_get();
    if (workspace_path == NULL) {
        fprintf(stderr, "[x] Failed to allocate workdir: workspace not set\n");
        return NULL;
    }

    len = asprintf(&ptr, "%s/%s", workspace_path, uuid_string);
    if (len == -1) {
        perror("[x] Failed to allocate workdir");
        return NULL;
    }

    return ptr;
}

static void cntr_statefile_path_resolve(cntr_t *container, char *buf, size_t size)
{
    snprintf(buf, size, "%s/state.json", container->workdir_path);
}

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
    int err;

    root = json_object_new_object();
    if (root == NULL) {
        fprintf(stderr, "[x] Failed to allocate container JSON object\n");
        goto error;
    }

    err = json_add_int32(root, "pid", container->pid);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize container.pid\n");
        goto error_put_root;
    }

    err = json_add_uint64(root, "start_time", container->start_time);
    if (err) {
        fprintf(stderr, "[x] Failed to serialize container.start_time\n");
        goto error_put_root;
    }

    obj = cntr_config_to_json(container->config);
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

static int cntr_from_json(json_object *root, cntr_t *container)
{
    json_object *obj;
    int err;

    err = json_get_int32(root, "pid", &container->pid);
    if (err) {
        fprintf(stderr, "[x] Failed to parse container.pid\n");
        return -1;
    }

    err = json_get_uint64(root, "start_time", &container->start_time);
    if (err) {
        fprintf(stderr, "[x] Failed to parse container.start_time\n");
        return -1;
    }

    err = json_get_object(root, "config", &obj);
    if (err || (err = cntr_config_from_json(obj, container->config))) {
        fprintf(stderr, "[x] Failed to parse container.config\n");
        return -1;
    }

    return 0;
}

cntr_config_t *cntr_config_new()
{
    cntr_config_t *config;

    config = calloc(1, sizeof(*config));
    if (config == NULL) {
        perror("[x] Failed to allocate config");
        return NULL;
    }

    return config;
}

cntr_config_t *cntr_config_clone(cntr_config_t *config)
{
    cntr_config_t *copy;
    int err;

    copy = cntr_config_new();
    if (copy == NULL)
        goto error;

    copy->rootfs_path = strdup(config->rootfs_path);
    if (copy->rootfs_path == NULL)
        goto error_free_config;

    copy->hostname = strdup(config->hostname);
    if (copy->hostname == NULL)
        goto error_free_config;

    copy->workdir = strdup(config->workdir);
    if (copy->workdir == NULL)
        goto error_free_config;

    copy->exec_len = config->exec_len;
    copy->exec = clone_string_array(config->exec, config->exec_len);
    if (copy->exec == NULL)
        goto error_free_config;

    copy->env_len = config->env_len;
    copy->env = clone_string_array(config->env, config->env_len);
    if (copy->env == NULL)
        goto error_free_config;

    err = cntr_creds_copy(&config->creds, &config->creds);
    if (err)
        goto error_free_config;

    copy->resources = config->resources;

    return copy;

error_free_config:
    perror("[x] Failed to allocate config");
    cntr_config_free(config);
error:
    return NULL;
}

void cntr_config_free(cntr_config_t *config)
{
    if (config == NULL)
        return;

    cntr_creds_destroy(&config->creds);
    ARRAY_FREE_DEEP(config->env);
    ARRAY_FREE_DEEP(config->exec);
    free(config->workdir);
    free(config->hostname);
    free(config->rootfs_path);
    free(config);
}

int cntr_config_parse(cntr_config_t *config, const char *str)
{
    json_object *json;
    enum json_tokener_error tkerr;
    int err;
    int ret = 0;

    json = json_tokener_parse_verbose(str, &tkerr);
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

    serialized = json_object_to_json_string_ext(json, JSON_FORMAT_COMPACT);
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

cntr_t *cntr_new(uuid_t id)
{
    cntr_t *container;

    container = calloc(1, sizeof(*container));
    if (container == NULL) {
        perror("[x] Failed to allocate container");
        goto error;
    }

    uuid_copy(container->id, id);

    container->workdir_path = cntr_workdir_path_alloc(id);
    if (container->workdir_path == NULL)
        goto error_free_container;

    return container;

error_free_container:
    free(container);
error:
    return NULL;
}

cntr_t *cntr_load(uuid_t id)
{
    cntr_t *container;
    int err;

    container = cntr_new(id);
    if (container == NULL)
        goto error;

    container->config = cntr_config_new();
    if(container->config == NULL)
        goto error_free_container;

    err = cntr_restore(container);
    if (err)
        goto error_free_container;

    return container;

error_free_container:
    cntr_free(container);
error:
    return NULL;
}

void cntr_free(cntr_t *container)
{
    if (container == NULL)
        return;

    cntr_config_free(container->config);
    free(container->workdir_path);
    free(container);
}

int cntr_restore(cntr_t *container)
{
    char path[PATH_MAX];
    json_object *json;
    int err;

    cntr_statefile_path_resolve(container, path, sizeof(path));

    json = json_object_from_file(path);
    if (json == NULL) {
        fprintf(stderr, "[x] Failed to load container: %s",
            json_util_get_last_err());
        return -1;
    }

    err = cntr_from_json(json, container);
    json_object_put(json);
    if (err)
        return -1;

    return 0;
}

int cntr_save(cntr_t *container)
{
    char path[PATH_MAX];
    json_object *json;
    int err;

    cntr_statefile_path_resolve(container, path, sizeof(path));

    json = cntr_to_json(container);
    if (json == NULL)
        return -1;

    err = json_object_to_file_ext(path, json, JSON_FORMAT_PRETTY);
    json_object_put(json);
    if (err) {
        fprintf(stderr, "[x] Failed to store container: %s",
            json_util_get_last_err());
        return -1;
    }

    return 0;
}
