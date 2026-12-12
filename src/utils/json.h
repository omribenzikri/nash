#ifndef _NASH_UTILS_JSON_H
#define _NASH_UTILS_JSON_H

#include <stddef.h>
#include <stdint.h>
#include <json-c/json_object.h>
#include <json-c/json_types.h>

int json_object_array_get_idx_typed(json_object *obj, size_t idx, json_type type, json_object **out);
int json_object_object_get_typed(json_object *obj, const char *key, json_type type, json_object **out);

int json_get_key_uint32(json_object *obj, const char *key, uint32_t *out);
int json_get_key_uint64(json_object *obj, const char *key, uint64_t *out);
int json_get_key_string(json_object *obj, const char *key, char **out);

int json_get_key_uint32_array(json_object *obj, const char *key, uint32_t **outp, size_t *outl);
int json_get_key_uint64_array(json_object *obj, const char *key, uint64_t **outp, size_t *outl);
int json_get_key_string_array(json_object *obj, const char *key, char ***outp, size_t *outl);

int json_get_idx_uint32(json_object *obj, size_t idx, uint32_t *out);
int json_get_idx_uint64(json_object *obj, size_t idx, uint64_t *out);
int json_get_idx_string(json_object *obj, size_t idx, char **out);

#endif
