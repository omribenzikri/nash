#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "container/settings.h"

static char *cntr_root_path = NULL;
static char **cntr_init_argv = NULL;

const char *cntr_settings_root_get()
{
    return cntr_root_path;
}

int cntr_settings_root_set(const char *path)
{
    char *new = NULL;

    if (path != NULL) {
        new = strdup(path);
        if (new == NULL) {
            perror("[x] Failed to allocate root path");
            return -1;
        }
    }

    if (cntr_root_path != NULL)
        free(cntr_root_path);

    cntr_root_path = new;
    return 0;
}

char *const *cntr_settings_init_get(void)
{
    return cntr_init_argv;
}

int cntr_settings_init_set(char *const *argv)
{
    char **new = NULL;
    size_t len = 0;
    size_t nalloc = 0;

    if (argv != NULL) {
        for (size_t i = 0; argv[i] != NULL; i++)
            len++;
        if (len == 0) {
            fprintf(stderr, "[x] Failed to set init: 0 args\n");
            goto error;
        }

        new = calloc(len + 1, sizeof(*new));
        if (new == NULL) {
            perror("[x] Failed to allocate init argv");
            goto error;
        }

        for (size_t i = 0; i < len; i++) {
            new[i] = strdup(argv[i]);
            if (new[i] == NULL) {
                perror("[x] Failed to allocate init arg");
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
