#include "watchdog.h"
#include <assert.h>
#include <string.h>

int main(void) {
    struct json_object *props = json_object_new_object();
    json_object_object_add(props, "size", json_object_new_string("S"));
    struct json_object *batch = watchdog_batch("wd_demo", "Buy", "/shop", props);
    json_object_put(props);
    assert(batch);
    struct json_object *event = json_object_array_get_idx(json_object_object_get(batch, "events"), 0);
    assert(!strcmp(json_object_get_string(json_object_object_get(event, "name")), "Buy"));
    assert(json_object_object_get(event, "props"));
    json_object_put(batch);
    assert(!watchdog_batch("wd_demo", " ", "/", NULL));
    assert(!watchdog_batch("wd_demo", "Buy", "/?x", NULL));
    assert(!watchdog_send("http://example.org", "wd_demo", "Buy", "/", NULL));
    return 0;
}
