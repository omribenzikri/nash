#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "container/settings.h"

static char *cntr_workspace_path = NULL;
static char **cntr_init_argv = NULL;

const char *cntr_settings_workspace_get()
{
    return cntr_workspace_path;
}

int cntr_settings_workspace_set(const char *path)
{
    char *new = NULL;

    if (path != NULL) {
        new = strdup(path);
        if (new == NULL) {
            perror("[x] Failed to allocate root path");
            return -1;
        }
    }

    if (cntr_workspace_path != NULL)
        free(cntr_workspace_path);

    cntr_workspace_path = new;
    return 0;
}

const char **cntr_settings_init_get(void)
{
    return (const char **)cntr_init_argv;
}

int cntr_settings_init_set(const char **argv)
{
    char **new = NULL;
    size_t len = 0;
    size_t nalloc = 0;

    if (argv != NULL) {
        for (size_t i = 0; argv[i] != NULL; i++) len++;

        new = calloc(len + 1, sizeof(*new));
        if (new == NULL) {
            perror("[x] Failed to allocate init argv");
            goto error;
        }

        for (size_t i = 0; i < len; i++) {
            new[i] = strdup(argv[i]);
            if (new[i] == NULL) {
                perror("[x] Failed to allocate init argv element");
                goto error_free_new;
            }
            nalloc++;
        }
        new[len] = NULL;
    }

    if (cntr_init_argv != NULL) {
        for (size_t i = 0; cntr_init_argv[i] != NULL; i++)
            free(cntr_init_argv[i]);
        free(cntr_init_argv);
    }

    cntr_init_argv = new;
    return 0;

error_free_new:
    while (nalloc > 0)
        free(new[--nalloc]);
    free(new);
error:
    return -1;
}
