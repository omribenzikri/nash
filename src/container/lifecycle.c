#define _GNU_SOURCE

#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <linux/sched.h>
#include <linux/limits.h>
#include <linux/close_range.h>
#include <uuid/uuid.h>
#include "utils/file.h"
#include "utils/sys.h"
#include "container/container.h"
#include "container/resources.h"
#include "container/common.h"
#include "container/settings.h"
#include "container/lifecycle.h"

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

static int cntr_startup(const char **argv, const char **envp, int sockfd)
{
    int err;

    err = close_range(STDERR_FILENO + 1, UINT_MAX, CLOSE_RANGE_CLOEXEC);
    if (err) {
        perror("[x] Failed to close inherited fds");
        return -1;
    }

    err = fcntl(sockfd, F_SETFD, 0);
    if (err) {
        perror("[x] Failed to clear sockfd flags");
        return -1;
    }

    // According to POSIX, execve doesn't modify the strings in argv[] and envp[]
    execve(argv[0], (char **)argv, (char **)envp);
    perror("[x] Failed to execute init");
    return -1;
}

static int cntr_clone(uuid_t id, int sockfd, pid_t *out)
{
    const int namespace_flags =
        CLONE_NEWNS | CLONE_NEWUTS | CLONE_NEWPID |
        CLONE_NEWIPC | CLONE_NEWCGROUP | CLONE_NEWTIME;
    struct clone_args args = {0};
    const char **init_argv;
    char sockfd_env[64];
    int cgroup_fd;
    pid_t pid;

    init_argv = cntr_settings_init_get();
    if (init_argv[0] == NULL) {
        fprintf(stderr, "[x] Failed to execute init: init argv not set\n");
        return -1;
    }

    snprintf(sockfd_env, sizeof(sockfd_env),
        "%s=%d", CNTR_BOOTSTRAP_SOCKFD_ENV, sockfd);

    cgroup_fd = cntr_cgroup_open(id);
    if (cgroup_fd == -1)
        return -1;

    args.flags = namespace_flags | CLONE_INTO_CGROUP;
    args.exit_signal = SIGCHLD;
    args.cgroup = cgroup_fd;

    pid = syscall(SYS_clone3, &args, sizeof(args));
    close(cgroup_fd);

    if (pid == -1) {
        perror("[x] Container clone failed");
        return -1;
    }
    else if (pid == 0) {
        cntr_startup(init_argv, (const char *[]){sockfd_env, NULL}, sockfd);
        exit(EXIT_FAILURE);
    }
    else {
        *out = pid;
        return 0;
    }
}

static int cntr_create_process(cntr_t *container, int sock_fds[2])
{
    int err;

    err = cntr_clone(container->id, sock_fds[1], &container->pid);
    if (err)
        return -1;

    err = get_proc_start_time(container->pid, &container->start_time);
    if (err)
        // TODO: cleanup created process
        return -1;

    err = cntr_bootstrap(sock_fds[0], container->config);
    if (err)
        // TODO: cleanup created process
        return -1;

    return 0;
}

static int cntr_create_internal(cntr_t *container, int sock_fds[2])
{
    int err;

    err = mkdir(container->workdir_path, S_IRWXU);
    if (err) {
        perror("[x] Failed to create container workdir");
        goto error;
    }

    err = cntr_cgroup_create(container->id, &container->config->resources);
    if (err)
        goto error_del_workdir;

    err = cntr_create_process(container, sock_fds);
    if (err)
        goto error_del_cgroup;

    err = cntr_save(container);
    if (err)
        // TODO: cleanup created process
        goto error_del_cgroup;

    return 0;

error_del_cgroup:
    cntr_cgroup_delete(container->id);
error_del_workdir:
    err = rmdir_recursive(container->workdir_path);
    if (err)
        perror("[x] Failed to delete container workdir");
error:
    return -1;
}

int cntr_create(uuid_t id, cntr_config_t *config)
{
    cntr_t *container;
    int sock_fds[2];
    int err;
    int ret = 0;

    container = cntr_new(id);
    if (container == NULL) {
        ret = -1;
        goto out;
    }

    container->config = cntr_config_clone(config);
    if (container->config == NULL) {
        ret = -1;
        goto out_free_container;
    }

    err = socketpair(AF_UNIX, SOCK_STREAM, 0, sock_fds);
    if (err) {
        perror("[x] Failed to create bootstrap socketpair");
        ret = -1;
        goto out_free_container;
    }

    err = cntr_create_internal(container, sock_fds);
    if (err) {
        ret = -1;
        goto out_close_sockerpair;
    }

out_close_sockerpair:
    close(sock_fds[0]);
    close(sock_fds[1]);
out_free_container:
    cntr_free(container);
out:
    return ret;
}

int cntr_inspect(uuid_t id, cntr_t **out)
{
    cntr_t *container;

    container = cntr_load(id);
    if (container == NULL)
        return -1;

    *out = container;
    return 0;
}

int cntr_delete(uuid_t id)
{
    cntr_t *container;
    int err;
    int ret = 0;

    container = cntr_load(id);
    if (container == NULL)
        return -1;

    err = cntr_cgroup_delete(id);
    if (err)
        ret = -1;

    err = rmdir_recursive(container->workdir_path);
    if (err) {
        perror("[x] Failed to delete container workdir");
        ret = -1;
    }

    cntr_free(container);
    return ret;
}
