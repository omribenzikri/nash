#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include <grp.h>
#include "utils/array.h"
#include "container/creds.h"

int cntr_creds_set(cntr_creds_t *creds)
{
    int err;

    err = setgroups(creds->sup_gids_len, creds->sup_gids);
    if (err) {
        perror("[x] Failed to set supplementary groups");
        return -1;
    }

    err = setgid(creds->gid);
    if (err) {
        perror("[x] Failed to set GID");
        return -1;
    }

    err = setuid(creds->uid);
    if (err) {
        perror("[x] Failed to set UID");
        return -1;
    }

    return 0;
}

int cntr_creds_copy(cntr_creds_t *dst, cntr_creds_t *src)
{
    dst->uid = src->uid;
    dst->gid = src->gid;

    src->sup_gids_len = dst->sup_gids_len;
    src->sup_gids = CLONE_ARRAY(dst->sup_gids, dst->sup_gids_len);
    if (src->sup_gids == NULL) {
        perror("[x] Failed to clone supplementary groups");
        return -1;
    }

    return 0;
}

void cntr_creds_destroy(cntr_creds_t *creds)
{
    free(creds->sup_gids);
}
