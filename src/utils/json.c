#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <json-c/json_object.h>
#include <json-c/json_types.h>
#include "utils/json.h"
#include "utils/macros.h"

static int json_object_object_get_typed(
    json_object *obj, const char *key, json_type type, json_object **out)
{
    json_object *val;
    bool found;

    if (!json_object_is_type(obj, json_type_object))
        return -1;

    found = json_object_object_get_ex(obj, key, &val);
    if (!found || !json_object_is_type(val, type))
        return -1;

    *out = val;
    return 0;
}

static int json_object_array_get_idx_typed(
    json_object *obj, size_t idx, json_type type, json_object **out)
{
    json_object *val;

    if (!json_object_is_type(obj, json_type_array))
        return -1;

    val = json_object_array_get_idx(obj, idx);
    if (val != NULL && !json_object_is_type(val, type))
        return -1;

    *out = val;
    return 0;
}

static int json_object_array_get_idx_string(json_object *obj, size_t idx, char **out)
{
    json_object *val;
    char *str;
    int err;

    err = json_object_array_get_idx_typed(obj, idx, json_type_string, &val);
    if (err)
        return -1;

    str = strdup(json_object_get_string(val));
    if (str == NULL)
        return -1;

    *out = str;
    return 0;
}

static int json_object_array_get_idx_uint64(json_object *obj, size_t idx, uint64_t *out)
{
    json_object *val;
    uint64_t num;
    int err;

    err = json_object_array_get_idx_typed(obj, idx, json_type_int, &val);
    if (err)
        return -1;

    errno = 0;
    num = json_object_get_uint64(val);
    if (errno != 0)
        return -1;

    *out = num;
    return 0;
}

static int json_object_array_get_idx_uint32(json_object *obj, size_t idx, uint32_t *out)
{
    uint64_t num;
    int err;

    err = json_object_array_get_idx_uint64(obj, idx, &num);
    if (err || num > UINT32_MAX)
        return -1;

    *out = num;
    return 0;
}

int json_get_object(json_object *obj, const char *key, json_object **out)
{
    return json_object_object_get_typed(obj, key, json_type_object, out);
}

int json_get_int32(json_object *obj, const char *key, int32_t *out)
{
    int64_t num;
    int err;

    err = json_get_int64(obj, key, &num);
    if (err || num > INT32_MAX)
        return -1;

    *out = num;
    return 0;
}

int json_get_int64(json_object *obj, const char *key, int64_t *out)
{
    json_object *val;
    int64_t num;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_int, &val);
    if (err)
        return -1;

    errno = 0;
    num = json_object_get_int64(val);
    if (errno != 0)
        return -1;

    *out = num;
    return 0;
}

int json_get_uint32(json_object *obj, const char *key, uint32_t *out)
{
    uint64_t num;
    int err;

    err = json_get_uint64(obj, key, &num);
    if (err || num > UINT32_MAX)
        return -1;

    *out = num;
    return 0;
}

int json_get_uint64(json_object *obj, const char *key, uint64_t *out)
{
    json_object *val;
    uint64_t num;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_int, &val);
    if (err)
        return -1;

    errno = 0;
    num = json_object_get_uint64(val);
    if (errno != 0)
        return -1;

    *out = num;
    return 0;
}

int json_get_string(json_object *obj, const char *key, char **out)
{
    json_object *val;
    char *str;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_string, &val);
    if (err)
        return -1;

    str = strdup(json_object_get_string(val));
    if (str == NULL)
        return -1;

    *out = str;
    return 0;
}

int json_get_uint32_array(json_object *obj, const char *key,
    uint32_t **outp, size_t *outl)
{
    ARRAY(uint32_t, arr);
    json_object *val;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_array, &val);
    if (err)
        goto error;

    arr = NULL;
    arr_len = json_object_array_length(val);

    if (arr_len > 0) {
        arr = calloc(arr_len, sizeof(*arr));
        if (arr == NULL)
            goto error;

        for (size_t i = 0; i < arr_len; i++) {
            err = json_object_array_get_idx_uint32(val, i, &arr[i]);
            if (err)
                goto error_free_arr;
        }
    }

    *outp = arr;
    *outl = arr_len;
    return 0;

error_free_arr:
    free(arr);
error:
    return -1;
}

int json_get_uint64_array(json_object *obj, const char *key,
    uint64_t **outp, size_t *outl)
{
    ARRAY(uint64_t, arr);
    json_object *val;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_array, &val);
    if (err)
        goto error;

    arr = NULL;
    arr_len = json_object_array_length(val);

    if (arr_len > 0) {
        arr = calloc(arr_len, sizeof(*arr));
        if (arr == NULL)
            goto error;

        for (size_t i = 0; i < arr_len; i++) {
            err = json_object_array_get_idx_uint64(val, i, &arr[i]);
            if (err)
                goto error_free_arr;
        }
    }

    *outp = arr;
    *outl = arr_len;
    return 0;

error_free_arr:
    free(arr);
error:
    return -1;
}

int json_get_string_array(json_object *obj, const char *key,
    char ***outp, size_t *outl)
{
    ARRAY(char *, arr);
    json_object *val;
    size_t nalloc = 0;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_array, &val);
    if (err)
        goto error;

    arr = NULL;
    arr_len = json_object_array_length(val);

    if (arr_len > 0) {
        arr = calloc(arr_len, sizeof(*arr));
        if (arr == NULL)
            goto error;

        for (size_t i = 0; i < arr_len; i++) {
            err = json_object_array_get_idx_string(val, i, &arr[i]);
            if (err)
                goto error_free_arr;
            nalloc++;
        }
    }

    *outp = arr;
    *outl = arr_len;
    return 0;

error_free_arr:
    while (nalloc > 0)
        free(arr[--nalloc]);
    free(arr);
error:
    return -1;
}

int json_add_object(json_object *obj, const char *key, json_object *in)
{
    int err;

    if (!json_object_is_type(obj, json_type_object))
        return -1;

    err = json_object_object_add(obj, key, in);
    return err ? -1 : 0;
}

int json_add_int32(json_object *obj, const char *key, int32_t in)
{
    return json_add_int64(obj, key, in);
}

int json_add_int64(json_object *obj, const char *key, int64_t in)
{
    json_object *val;
    int err;

    val = json_object_new_int64(in);
    if (val == NULL)
        goto error;

    err = json_object_object_add(obj, key, val);
    if (err)
        goto error_free_val;

    return 0;

error_free_val:
    json_object_put(val);
error:
    return -1;
}

int json_add_uint32(json_object *obj, const char *key, uint32_t in)
{
    return json_add_uint64(obj, key, in);
}

int json_add_uint64(json_object *obj, const char *key, uint64_t in)
{
    json_object *val;
    int err;

    val = json_object_new_uint64(in);
    if (val == NULL)
        goto error;

    err = json_object_object_add(obj, key, val);
    if (err)
        goto error_free_val;

    return 0;

error_free_val:
    json_object_put(val);
error:
    return -1;
}

int json_add_string(json_object *obj, const char *key, const char *in)
{
    json_object *val;
    int err;

    val = json_object_new_string(in);
    if (val == NULL)
        goto error;

    err = json_object_object_add(obj, key, val);
    if (err)
        goto error_free_val;

    return 0;

error_free_val:
    json_object_put(val);
error:
    return -1;
}

int json_add_uint32_array(json_object *obj, const char *key, uint32_t *buf, size_t len)
{
    json_object *arr;
    json_object *elem;
    int err;

    arr = json_object_new_array();
    if (arr == NULL)
        goto error;

    for (size_t i = 0; i < len; i++) {
        elem = json_object_new_uint64(buf[i]);
        if (elem == NULL)
            goto error_free_arr;

        err = json_object_array_add(arr, elem);
        if (err) {
            json_object_put(elem);
            goto error_free_arr;
        }
    }

    err = json_object_object_add(obj, key, arr);
    if (err)
        goto error_free_arr;

    return 0;

error_free_arr:
    json_object_put(arr);
error:
    return -1;
}

int json_add_uint64_array(json_object *obj, const char *key, uint64_t *buf, size_t len)
{
    json_object *arr;
    json_object *elem;
    int err;

    arr = json_object_new_array();
    if (arr == NULL)
        goto error;

    for (size_t i = 0; i < len; i++) {
        elem = json_object_new_uint64(buf[i]);
        if (elem == NULL)
            goto error_free_arr;

        err = json_object_array_add(arr, elem);
        if (err) {
            json_object_put(elem);
            goto error_free_arr;
        }
    }

    err = json_object_object_add(obj, key, arr);
    if (err)
        goto error_free_arr;

    return 0;

error_free_arr:
    json_object_put(arr);
error:
    return -1;
}

int json_add_string_array(json_object *obj, const char *key, char **buf, size_t len)
{
    json_object *arr;
    json_object *elem;
    int err;

    arr = json_object_new_array();
    if (arr == NULL)
        goto error;

    for (size_t i = 0; i < len; i++) {
        elem = json_object_new_string(buf[i]);
        if (elem == NULL)
            goto error_free_arr;

        err = json_object_array_add(arr, elem);
        if (err) {
            json_object_put(elem);
            goto error_free_arr;
        }
    }

    err = json_object_object_add(obj, key, arr);
    if (err)
        goto error_free_arr;

    return 0;

error_free_arr:
    json_object_put(arr);
error:
    return -1;
}
