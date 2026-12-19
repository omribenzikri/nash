#ifndef _NASH_UTILS_JSON_H
#define _NASH_UTILS_JSON_H

#include <stddef.h>
#include <stdint.h>
#include <json-c/json_object.h>
#include <json-c/json_types.h>

#define JSON_FORMAT_PRETTY JSON_C_TO_STRING_PRETTY | JSON_C_TO_STRING_SPACED | JSON_C_TO_STRING_NOSLASHESCAPE
#define JSON_FORMAT_COMPACT JSON_C_TO_STRING_NOSLASHESCAPE

int json_get_object(json_object *obj, const char *key, json_object **out);
int json_get_int32(json_object *obj, const char *key, int32_t *out);
int json_get_int64(json_object *obj, const char *key, int64_t *out);
int json_get_uint32(json_object *obj, const char *key, uint32_t *out);
int json_get_uint64(json_object *obj, const char *key, uint64_t *out);
int json_get_string(json_object *obj, const char *key, char **out);

int json_get_uint32_array(json_object *obj, const char *key, uint32_t **outp, size_t *outl);
int json_get_uint64_array(json_object *obj, const char *key, uint64_t **outp, size_t *outl);
int json_get_string_array(json_object *obj, const char *key, char ***outp, size_t *outl);

int json_add_object(json_object *obj, const char *key, json_object *in);
int json_add_int32(json_object *obj, const char *key, int32_t in);
int json_add_int64(json_object *obj, const char *key, int64_t in);
int json_add_uint32(json_object *obj, const char *key, uint32_t in);
int json_add_uint64(json_object *obj, const char *key, uint64_t in);
int json_add_string(json_object *obj, const char *key, const char *in);

int json_add_uint32_array(json_object *obj, const char *key, uint32_t *buf, size_t len);
int json_add_uint64_array(json_object *obj, const char *key, uint64_t *buf, size_t len);
int json_add_string_array(json_object *obj, const char *key, char **buf, size_t len);

#endif
