#pragma once
#include <json-c/json.h>

/* The caller owns props and the returned JSON object. NULL indicates failure. */
struct json_object *watchdog_batch(const char *site, const char *name, const char *path,
                                   struct json_object *props);
long watchdog_send(const char *endpoint, const char *site, const char *name,
                   const char *path, struct json_object *props);
