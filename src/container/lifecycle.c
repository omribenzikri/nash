#define _GNU_SOURCE

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <signal.h>
#include <limits.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <linux/sched.h>
#include <linux/limits.h>
#include <uuid/uuid.h>
#include "utils/file.h"
#include "container/container.h"
#include "container/filesystem.h"
#include "container/capabilities.h"
#include "container/creds.h"
#include "container/resources.h"
#include "container/common.h"
#include "container/settings.h"
#include "container/lifecycle.h"

#define CNTR_GEN_HOSTNAME_LEN 13

static int cntr_proc_starttime_get(pid_t pid, uint64_t *out)
{
    char path[PATH_MAX];
    FILE *stream;
    char buffer[4096];
    size_t nread;
    char *cursor;
    char *end;
    int ret = 0;

    snprintf(path, sizeof(path), "/proc/%d/stat", pid);

    stream = fopen(path, "r");
    if (stream == NULL) {
        perror("[x] Failed to open process stat file");
        ret = -1;
        goto out;
    }

    nread = fread(buffer, 1, sizeof(buffer) - 1, stream);
    if (nread == 0) {
        perror("[x] Failed to read from process stat file");
        ret = -1;
        goto out_close_stream;
    }
    buffer[nread] = '\0';

    // Skip the comm field (which can contain spaces)
    cursor = strrchr(buffer, ')');
    if (cursor == NULL) {
        fprintf(stderr, "[x] Failed to parse process stat file\n");
        ret = -1;
        goto out_close_stream;
    }
    cursor += 3;

    // Skip fields 3..21
    for (int i = 0; i < 19; i++) {
        cursor = strchr(cursor, ' ');
        if (cursor == NULL) {
            fprintf(stderr, "[x] Failed to parse process stat file\n");
            ret = -1;
            goto out_close_stream;
        }
        cursor++;
    }

    *out = strtoull(cursor, &end, 10);
    if (end == cursor) {
        fprintf(stderr, "[x] Failed to parse process start time\n");
        ret = -1;
        goto out_close_stream;
    }

out_close_stream:
    fclose(stream);
out:
    return ret;
}

static int cntr_proc_btime_get(uint64_t *out)
{
    FILE *stream;
    char buffer[4096];
    uint64_t btime;
    int matched;
    int ret = 0;

    stream = fopen("/proc/stat", "r");
    if (stream == NULL) {
        perror("[x] Failed to open stat file");
        ret = -1;
        goto out;
    }

    while (fgets(buffer, sizeof(buffer), stream) != NULL) {
        matched = sscanf(buffer, "btime %lu", &btime);
        if (matched == 1) {
            *out = btime;
            goto out_close_stream;
        }
    }

    fprintf(stderr, "[x] Failed to read boot time\n");
    ret = -1;

out_close_stream:
    fclose(stream);
out:
    return ret;
}

static int cntr_start_time_resolve(pid_t pid, uint64_t *out)
{
    uint64_t ticks;
    uint64_t btime;
    long hz;
    int err;

    err = cntr_proc_starttime_get(pid, &ticks);
    if (err)
        return -1;

    err = cntr_proc_btime_get(&btime);
    if (err)
        return -1;

    hz = sysconf(_SC_CLK_TCK);
    *out = (btime + (ticks / hz));

    return 0;
}

static int cntr_workspace_path_resolve(uuid_t id, char *buf, size_t size)
{
    const char *root_path = cntr_settings_root_get();
    char uuid_string[UUID_STR_LEN];

    if (root_path == NULL) {
        fprintf(stderr, "[x] Failed to resolve workspace path: root path not set\n");
        return -1;
    }

    uuid_unparse_lower(id, uuid_string);
    snprintf(buf, size, "%s/%s", root_path, uuid_string);

    return 0;
}

static int cntr_state_store(cntr_t *container, const char *workspace_path)
{
    char state_path[PATH_MAX * 2];
    int err;

    snprintf(state_path, sizeof(state_path), "%s/state.json", workspace_path);

    err = cntr_dump(container, state_path);
    if (err)
        return -1;

    return 0;
}

static int cntr_bootstrap(int sockfd, cntr_config_t *config)
{
    char *serialized;
    size_t size;
    ssize_t nwritten;
    int err;
    int ret = 0;

    err = cntr_config_serialize(config, &serialized);
    if (err) {
        ret = -1;
        goto out;
    }

    size = strlen(serialized) + 1;
    if (size > CNTR_BOOTSTRAP_CONFIG_MAX_LEN) {
        fprintf(stderr, "[x] Serialized bootstrap config exceeds max length\n");
        ret = -1;
        goto out_free_serialized;
    }

    nwritten = write(sockfd, serialized, size);
    if (nwritten == -1) {
        perror("[x] Failed to write bootstrap config");
        ret = -1;
        goto out_free_serialized;
    }

out_free_serialized:
    free(serialized);
out:
    return ret;
}

static void cntr_hostname_generate(uuid_t id, char *buf, size_t size)
{
    char uuid_string[UUID_STR_LEN];
    char *hostname;

    assert(CNTR_GEN_HOSTNAME_LEN < HOST_NAME_MAX);
    assert(CNTR_GEN_HOSTNAME_LEN < UUID_STR_LEN);
    uuid_unparse_lower(id, uuid_string);

    hostname = uuid_string + sizeof(uuid_string) - CNTR_GEN_HOSTNAME_LEN;
    snprintf(buf, size, "%s", hostname);
}

static int cntr_exec(cntr_config_t *config)
{
    char *path;
    char **argv = NULL;
    char **envp = NULL;

    if (config->exec_len < 1) {
        fprintf(stderr, "[x] Failed to execute: no executable provided\n");
        goto error;
    }

    path = config->exec[0];

    argv = realloc(config->exec, (config->exec_len + 1) * sizeof(*argv));
    if (argv == NULL) {
        perror("[x] Failed to allocate argv");
        goto error;
    }
    argv[config->exec_len] = NULL;

    envp = realloc(config->env, (config->env_len + 1) * sizeof(*envp));
    if (envp == NULL) {
        perror("[x] Failed to allocate envp");
        goto error;
    }
    envp[config->env_len] = NULL;

    execve(path, argv, envp);
    perror("[x] Failed to execute container program");

error:
    if (argv) free(argv);
    if (envp) free(envp);
    return -1;
}

static int cntr_init(cntr_config_t *config)
{
    int err;

    err = sethostname(config->hostname, strlen(config->hostname));
    if (err) {
        perror("[x] Failed to set container hostname");
        return -1;
    }

    err = cntr_pivot_root(config->rootfs_path, config->workdir) ||
          cntr_filesystem_init() ||
          cntr_caps_drop() ||
          cntr_creds_set(&config->creds);
    if (err)
        exit(EXIT_FAILURE);

    cntr_exec(config);
    exit(EXIT_FAILURE);
}

static int cntr_clone(uuid_t id, int sockfd, pid_t *out)
{
    const int namespace_flags =
        CLONE_NEWNS | CLONE_NEWUTS | CLONE_NEWPID |
        CLONE_NEWIPC | CLONE_NEWCGROUP | CLONE_NEWTIME;
    struct clone_args args = {0};

    char boot_sockfd_env[64];
    char *const init_envp[] = { boot_sockfd_env, NULL };
    char *const *init_argv;
    int cgroup_fd;
    pid_t pid;

    init_argv = cntr_settings_init_get();
    if (init_argv[0] == NULL) {
        fprintf(stderr, "[x] Failed to execute init: init argv not set\n");
        return -1;
    }

    snprintf(boot_sockfd_env, sizeof(boot_sockfd_env),
        "%s=%d", CNTR_BOOTSTRAP_SOCKFD_ENV, sockfd);

    cgroup_fd = cntr_cgroup_open(id);
    if (cgroup_fd == -1)
        return -1;

    args.flags = namespace_flags | CLONE_INTO_CGROUP;
    args.exit_signal = SIGCHLD;
    args.cgroup = cgroup_fd;

    pid = syscall(SYS_clone3, &args, sizeof(args));
    if (pid == -1) {
        perror("[x] Container clone failed");
        return -1;
    }
    close(cgroup_fd);

    if (pid == 0) {
        execve(init_argv[0], init_argv, init_envp);
        perror("[x] Failed to execute init");
        exit(EXIT_FAILURE);
        (void)cntr_init;
    }

    *out = pid;
    return 0;
}

static int cntr_create_internal(
    cntr_t *container, int sock_fds[2], const char *workspace_path)
{
    int err;

    err = cntr_clone(container->id, sock_fds[1], &container->pid);
    if (err)
        return -1;

    err = cntr_start_time_resolve(container->pid, &container->start_time);
    if (err)
        // TODO: cleanup created process
        return -1;

    err = cntr_state_store(container, workspace_path);
    if (err)
        // TODO: cleanup created process
        return -1;

    err = cntr_bootstrap(sock_fds[0], &container->config);
    if (err)
        // TODO: cleanup created process
        return -1;

    return 0;
}

int cntr_create(uuid_t id, cntr_config_t *config, pid_t *out)
{
    cntr_t container = {0};
    char hostname[HOST_NAME_MAX];
    char workspace_path[PATH_MAX];
    int sock_fds[2];
    int err;

    if (config->hostname == NULL) {
        cntr_hostname_generate(id, hostname, sizeof(hostname));
        config->hostname = hostname;
    }

    uuid_copy(container.id, id);
    container.config = *config;

    cntr_workspace_path_resolve(id, workspace_path, sizeof(workspace_path));

    err = mkdir(workspace_path, S_IRWXU);
    if (err) {
        perror("[x] Failed to create container workspace");
        goto error;
    }

    err = cntr_cgroup_create(id, &config->resources);
    if (err)
        goto error_del_workspace;

    err = socketpair(AF_UNIX, SOCK_STREAM, 0, sock_fds);
    if (err) {
        perror("[x] Failed to create bootstrap socket pair");
        goto error_del_cgroup;
    }

    err = cntr_create_internal(&container, sock_fds, workspace_path);
    close(sock_fds[0]);
    close(sock_fds[1]);
    if (err)
        // TODO: cleanup created process
        goto error_del_cgroup;

    *out = container.pid;
    return 0;

error_del_cgroup:
    cntr_cgroup_delete(id);
error_del_workspace:
    err = rmdir_recursive(workspace_path);
    if (err)
        perror("[x] Failed to delete container workspace");
error:
    return -1;
}

int cntr_delete(uuid_t id)
{
    char workspace_path[PATH_MAX];
    int err;

    cntr_workspace_path_resolve(id, workspace_path, sizeof(workspace_path));

    err = cntr_cgroup_delete(id);
    if (err)
        return -1;

    err = rmdir_recursive(workspace_path);
    if (err) {
        perror("[x] Failed to delete container workspace");
        return -1;
    }

    return 0;
}
