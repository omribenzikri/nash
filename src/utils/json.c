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

int json_object_object_get_typed(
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

int json_object_array_get_idx_typed(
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

int json_get_key_uint32(json_object *obj, const char *key, uint32_t *out)
{
    uint64_t num;
    int err;

    err = json_get_key_uint64(obj, key, &num);
    if (err || num > UINT32_MAX)
        return -1;

    *out = num;
    return 0;
}

int json_get_key_uint32_array(json_object *obj, const char *key,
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
            err = json_get_idx_uint32(val, i, &arr[i]);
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

int json_get_key_uint64(json_object *obj, const char *key, uint64_t *out)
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

int json_get_key_uint64_array(json_object *obj, const char *key,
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
            err = json_get_idx_uint64(val, i, &arr[i]);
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

int json_get_key_string(json_object *obj, const char *key, char **out)
{
    json_object *val;
    int err;

    err = json_object_object_get_typed(obj, key, json_type_string, &val);
    if (err)
        return -1;

    *out = strdup(json_object_get_string(val));
    return *out == NULL ? -1 : 0;
}

int json_get_key_string_array(json_object *obj, const char *key,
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
            err = json_get_idx_string(val, i, &arr[i]);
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

int json_get_idx_uint32(json_object *obj, size_t idx, uint32_t *out)
{
    uint64_t num;
    int err;

    err = json_get_idx_uint64(obj, idx, &num);
    if (err || num > UINT32_MAX)
        return -1;

    *out = num;
    return 0;
}

int json_get_idx_uint64(json_object *obj, size_t idx, uint64_t *out)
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

int json_get_idx_string(json_object *obj, size_t idx, char **out)
{
    json_object *val;
    int err;

    err = json_object_array_get_idx_typed(obj, idx, json_type_string, &val);
    if (err)
        return -1;

    *out = strdup(json_object_get_string(val));
    return *out == NULL ? -1 : 0;
}
