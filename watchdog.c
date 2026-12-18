#include "watchdog.h"
#include <curl/curl.h>
#include <string.h>

static int clean(const char *s) {
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p)
        if (*p < 32 || *p == 127 || (*p == 194 && p[1] >= 128 && p[1] <= 159)) return 0;
    return 1;
}

static const char *encode(struct json_object *value) {
    return json_object_to_json_string_ext(value, JSON_C_TO_STRING_PLAIN | JSON_C_TO_STRING_NOSLASHESCAPE);
}

struct json_object *watchdog_batch(const char *site, const char *name, const char *path,
                                   struct json_object *props) {
    if (!site || !*site || !name || !name[strspn(name, " ")] || strlen(name) > 80 ||
        !path || *path != '/' || strlen(path) > 1024 || strpbrk(path, "?#") ||
        !clean(name) || !clean(path)) return NULL;
    if (props && (!json_object_is_type(props, json_type_object) || strlen(encode(props)) > 2048))
        return NULL;

    struct json_object *batch = json_object_new_object();
    struct json_object *events = json_object_new_array();
    struct json_object *event = json_object_new_object();
    if (!batch || !events || !event) {
        json_object_put(batch);
        json_object_put(events);
        json_object_put(event);
        return NULL;
    }
    json_object_object_add(batch, "site", json_object_new_string(site));
    json_object_object_add(batch, "events", events);
    json_object_array_add(events, event);
    json_object_object_add(event, "name", json_object_new_string(name));
    json_object_object_add(event, "path", json_object_new_string(path));
    if (props) json_object_object_add(event, "props", json_object_get(props));
    if (strlen(encode(batch)) <= 32768) return batch;
    json_object_put(batch);
    return NULL;
}

static size_t discard(char *ptr, size_t size, size_t n, void *context) {
    (void)ptr;
    (void)context;
    return size * n;
}

static long post(const char *endpoint, const char *body) {
    if (!endpoint || strncmp(endpoint, "https://", 8) != 0 || strpbrk(endpoint, "?#@"))
        return 0;
    CURL *http = curl_easy_init();
    if (!http) return 0;
    struct curl_slist *headers = curl_slist_append(NULL, "Content-Type: text/plain;charset=UTF-8");
    long status = 0;
    if (headers &&
        curl_easy_setopt(http, CURLOPT_URL, endpoint) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_PROTOCOLS_STR, "https") == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_FOLLOWLOCATION, 0L) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_NOSIGNAL, 1L) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_TIMEOUT, 10L) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_HTTPHEADER, headers) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_USERAGENT, "WatchdogC/1") == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_POSTFIELDS, body) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_WRITEFUNCTION, discard) == CURLE_OK &&
        curl_easy_perform(http) == CURLE_OK) {
        curl_easy_getinfo(http, CURLINFO_RESPONSE_CODE, &status);
    }
    curl_easy_cleanup(http);
    curl_slist_free_all(headers);
    return status;
}

long watchdog_send(const char *endpoint, const char *site, const char *name,
                   const char *path, struct json_object *props) {
    struct json_object *batch = watchdog_batch(site, name, path, props);
    if (!batch) return 0;
    long status = post(endpoint, encode(batch));
    json_object_put(batch);
    return status;
}
