#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/stat.h>
#include <linux/limits.h>
#include <uuid/uuid.h>
#include <container/lifecycle.h>
#include <container/container.h>
#include "utils/file.h"
#include "engine/common/constants.h"
#include "engine/image/image.h"
#include "engine/common/container_config.h"
#include "engine/container/init.h"
#include "engine/container/container.h"

static void nsh_resolve_container_workdir_path(
    uuid_t container_id, char *buf, size_t size)
{
    char uuid_string[UUID_STR_LEN];
    uuid_unparse_lower(container_id, uuid_string);

    snprintf(buf, size, "%s/%s", NSH_WORKDIR_CONTAINERS, uuid_string);
}

static void nsh_resolve_container_rootfs_path(
    const char *workdir_path, char *buf, size_t size)
{
    snprintf(buf, size, "%s/rootfs", workdir_path);
}

static int nsh_container_init_internal(
    nsh_container_t *container, nsh_image_t *image,
    nsh_container_params_t *user_params)
{
    char workdir_path[PATH_MAX];
    char rootfs_path[PATH_MAX * 2];
    nsh_container_config_t image_config;
    nsh_init_context_t ctx = {
        .rootfs_path = rootfs_path,
        .user_params = user_params,
        .image_config = &image_config
    };
    int err;

    uuid_generate_random(container->id);
    uuid_copy(ctx.container_id, container->id);

    nsh_resolve_container_workdir_path(container->id,
        workdir_path, sizeof(workdir_path));
    nsh_resolve_container_rootfs_path(workdir_path,
        rootfs_path, sizeof(rootfs_path));

    err = mkdir(workdir_path, S_IRWXU);
    if (err)
        goto error;

    err = nsh_image_rootfs_prepare(
        image, workdir_path, rootfs_path);
    if (err)
        goto error_delete_workdir;

    nsh_image_config_load(image, &image_config);

    err = nsh_run_config_init(&container->config, &ctx);
    if (err)
        goto error_destroy_rootfs;

    return 0;

error_destroy_rootfs:
    nsh_image_rootfs_destroy(rootfs_path);
error_delete_workdir:
    rmdir_recursive(workdir_path);
error:
    return -1;
}

static int nsh_container_init(
    nsh_container_t *container, nsh_container_params_t *params)
{
    nsh_image_t *image;
    int ret = 0;
    int err;

    image = nsh_image_load(params->image_name);
    if (image == NULL) {
        fprintf(stderr, "[x] Failed to load image\n");
        ret = -1;
        goto out;
    }

    err = nsh_container_init_internal(container, image, params);
    if (err) {
        ret = -1;
        goto out_free_image;
    }

out_free_image:
    nsh_image_free(image);
out:
    return ret;
}

static void nsh_container_cleanup(nsh_container_t *container)
{
    char workdir_path[PATH_MAX];

    nsh_resolve_container_workdir_path(container->id,
        workdir_path, sizeof(workdir_path));

    nsh_image_rootfs_destroy(container->config.rootfs_path);
    rmdir_recursive(workdir_path);
}

static void nsh_container_destroy(nsh_container_t *container)
{
    nsh_run_config_destroy(&container->config);
}

nsh_container_t *nsh_container_create(nsh_container_params_t *params)
{
    nsh_container_t *container;
    cntr_t *cntr;
    int err;

    container = calloc(1, sizeof(*container));
    if (container == NULL) {
        perror("[x] Failed to allocate container");
        goto error;
    }

    err = nsh_container_init(container, params);
    if (err)
        goto error_free_container;

    err = cntr_create(container->id, &container->config);
    if (err)
        goto error_cleanup_destroy_container;

    err = cntr_inspect(container->id, &cntr);
    if (err)
        goto error_delete_container;

    container->pid = cntr->pid;
    cntr_free(cntr);

    return container;

error_delete_container:
    cntr_delete(container->id);
error_cleanup_destroy_container:
    nsh_container_cleanup(container);
    nsh_container_destroy(container);
error_free_container:
    free(container);
error:
    return NULL;
}

void nsh_container_delete(nsh_container_t *container)
{
    cntr_delete(container->id);
    nsh_container_cleanup(container);
}

void nsh_container_free(nsh_container_t *container)
{
    nsh_container_destroy(container);
    free(container);
}
