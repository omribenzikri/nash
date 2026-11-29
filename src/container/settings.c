#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "container/settings.h"

static char *cntr_root_path = NULL;

const char *cntr_settings_root_get()
{
    return cntr_root_path;
}

int cntr_settings_root_set(const char *path)
{
    char *new;

    if (path == NULL)
        new = NULL;
    else {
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
