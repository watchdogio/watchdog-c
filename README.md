# Watchdog for C

Send a screen view or a custom action to your [Watchdog](https://watchdog.io) site. Each call submits one event and returns the HTTP status. Run the example only after consent and replace the sample values with your public site ID and your own HTTPS endpoint.

## Set up

Build `watchdog.c` with C11, libcurl 7.85+ and json-c 0.16+. Initialize libcurl once at process startup before creating worker threads.

Configure [POST /insights](https://watchdog.io/docs/first-party#wire-contract-for-any-server) on your server. Keep the proxy key there. Use a fixed URL from trusted configuration. A native client typically sends no Origin header. For strict websites use a separate app site with relaxed origins. Never invent an Origin.

## Record an event

```c
#include "watchdog.h"
#include <curl/curl.h>

int main(void) {
    if (curl_global_init(CURL_GLOBAL_DEFAULT)) return 1;
    long status = watchdog_send("https://example.org/insights", "wd_YOUR_SITE_ID",
                                "pageview", "/catalog", NULL);
    curl_global_cleanup();
    return status == 202 ? 0 : 1;
}
```

Pass UTF-8 strings and an optional borrowed json-c object. Release the object after the call. Zero means invalid input or transport failure. Calls block for up to the configured curl timeout.

Use `pageview` once per visible screen change. An action like `SortChanged` counts separately and does not extend the five-minute online window. Use stable paths without queries, fragments, user IDs or search terms. Keep labels and properties free of personal data. Watchdog stores them in your archive.

## Check delivery

| Result | Meaning |
| --- | --- |
| 202 | Accepted. Look for the path or action in Real-time. |
| 204 | Discarded. Do not retry. |
| 400 or 413 | Check JSON, UTF-8 byte limits and field names. |
| 403 or 404 | Check site, route, server key and origin settings. |
| Other status or network failure | Delivery is unconfirmed. Avoid automatic retries to prevent duplicates. |

The [collection guide](https://watchdog.io/docs/native-apps) covers the wire format. These calls represent the device sending them. A backend sending requests on behalf of visitors must follow the [proxy rules](https://watchdog.io/docs/first-party) to preserve visitor attribution.

## Test locally

```sh
cc -std=c11 watchdog.c test.c $(pkg-config --cflags --libs libcurl json-c) -o test-client
./test-client
```
