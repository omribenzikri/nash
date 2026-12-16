#include <stdio.h>
#include <unistd.h>
#include <libgen.h>
#include <sys/stat.h>
#include <linux/limits.h>
#include <container/settings.h>
#include "utils/file.h"
#include "engine/common/constants.h"
#include "engine/persistence/database.h"
#include "engine/startup.h"

static int nsh_engine_workdir_create()
{
    int err;

    err = mkdir_missing(NSH_WORKDIR, S_IRWXU);
    if (err) {
        perror("[x] Failed to create " NSH_WORKDIR);
        return -1;
    }

    err = mkdir_missing(NSH_WORKDIR_CONTAINERS, S_IRWXU);
    if (err) {
        perror("[x] Failed to create " NSH_WORKDIR_CONTAINERS);
        return -1;
    }

    err = mkdir_missing(NSH_WORKDIR_IMAGES, S_IRWXU);
    if (err) {
        perror("[x] Failed to create " NSH_WORKDIR_IMAGES);
        return -1;
    }

    return 0;
}

static int nsh_engine_tempdir_create()
{
    int err;

    err = mkdir_missing(NSH_TEMPDIR, S_IRWXU);
    if (err) {
        perror("[x] Failed to create " NSH_TEMPDIR);
        return -1;
    }

    return 0;
}


static int nsh_runtime_configure()
{
    char engine_path[PATH_MAX];
    char init_path[PATH_MAX];
    char *init_argv[2] = { init_path, NULL };
    ssize_t len;
    int err;

    len = readlink("/proc/self/exe", engine_path, sizeof(engine_path) - 1);
    if (len == -1) {
        perror("[x] Failed to read engine path");
        return -1;
    }
    engine_path[len] = '\0';

    snprintf(init_path, sizeof(init_path), "%s/nash-init", dirname(engine_path));

    err = cntr_settings_workspace_set(NSH_TEMPDIR) ||
          cntr_settings_init_set((const char **)init_argv);

    return err ? -1 : 0;
}

int nsh_engine_startup()
{
    int err;

    err = nsh_engine_workdir_create() ||
          nsh_engine_tempdir_create() ||
          nsh_database_create()       ||
          nsh_runtime_configure();

    return err ? -1 : 0;
}
