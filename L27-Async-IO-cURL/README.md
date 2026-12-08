# Lecture 27 — Asynchronous I/O with cURL

Slides: [slides.pdf](slides.pdf)

Network requests are a natural fit for asynchronous I/O: start one request, then start more without waiting for the first. Lecture 26 did that with raw sockets. Usually we'd rather use **libcurl** (Lecture 8), and it can work asynchronously too, through the **multi interface**.

## 1. Recap: The Easy Interface Blocks

```c
curl_global_init( CURL_GLOBAL_DEFAULT );
CURL *curl = curl_easy_init();
if ( curl ) {
    curl_easy_setopt( curl, CURLOPT_URL, "https://example.com/" );
    CURLcode res = curl_easy_perform( curl );       /* BLOCKS until the transfer finishes */
    if ( res != CURLE_OK ) {
        fprintf( stderr, "curl_easy_perform() failed: %s\n", curl_easy_strerror( res ) );
    }
    curl_easy_cleanup( curl );
}
curl_global_cleanup();
```

## 2. The Multi Handle

A **multi handle** (`CURLM *`) holds **many easy handles**. You start them all, then **check on their progress** instead of waiting for each one.

1. `curl_global_init` as before.
2. `curl_multi_init()` creates the multi handle.
3. For each transfer: `curl_easy_init()`, set its options as usual, then **`curl_multi_add_handle( cm, eh )`**.
4. **`curl_multi_perform( cm, &still_running )`** starts the transfers or moves them along. It **doesn't block**. `still_running` is set to how many are **still in progress**; 0 means all done.
   - Call it **repeatedly**. It doesn't restart anything; it just makes progress and updates the count.
   - The point is to **do something useful** in between. Otherwise you might as well be synchronous.
5. Nothing else to do? **`curl_multi_wait( cm, NULL, 0, timeout_ms, &numfds )`** blocks until something happens or the timeout passes.
   - In this course the extra-fds array is always `NULL` and its count is always `0`.
   - `numfds` gets the number of "interesting" events. The spec doesn't really say what that means.
6. Callbacks (like your write function) run during `perform`, as usual.
7. **`curl_multi_info_read( cm, &msgs_left )`** returns a `CURLMsg *` for the next handle that has news, or `NULL`. `msgs_left` is how many more messages are waiting.
   - `msg->msg == CURLMSG_DONE` means this transfer is **finished**.
   - `msg->data.result` is its `CURLcode`. **`CURLE_OK` means success**, anything else is an error.
   - `msg->easy_handle` is which easy handle it was.
   - There's a **status** ("done") and a **result** ("done *successfully*?"), and they're separate.
8. For each finished handle: **`curl_multi_remove_handle( cm, eh )`**, then `curl_easy_cleanup( eh )`.
9. Finally: `curl_multi_cleanup( cm )`, then `curl_global_cleanup()`.

### Example (Clemens Gruber, lightly modified)

```c
#include <curl/multi.h>
#define MAX_WAIT_MSECS 30*1000
const char *urls[] = { "http://www.microsoft.com", "http://www.yahoo.com",
                       "http://www.wikipedia.org", "http://slashdot.org" };
#define CNT 4

size_t cb( char *d, size_t n, size_t l, void *p ) {
    return n * l;                                   /* ignore the data */
}

void init( CURLM *cm, int i ) {
    CURL *eh = curl_easy_init();
    curl_easy_setopt( eh, CURLOPT_WRITEFUNCTION, cb );
    curl_easy_setopt( eh, CURLOPT_HEADER, 0L );
    curl_easy_setopt( eh, CURLOPT_URL, urls[i] );
    curl_easy_setopt( eh, CURLOPT_PRIVATE, urls[i] );     /* stash anything you like */
    curl_easy_setopt( eh, CURLOPT_VERBOSE, 0L );
    curl_multi_add_handle( cm, eh );
}

int main( int argc, char **argv ) {
    CURLM *cm = NULL;
    CURL *eh = NULL;
    CURLMsg *msg = NULL;
    int still_running = 0, msgs_left = 0;
    long http_status_code;
    const char *szUrl;

    curl_global_init( CURL_GLOBAL_ALL );
    cm = curl_multi_init( );
    for ( int i = 0; i < CNT; ++i ) {
        init( cm, i );
    }

    curl_multi_perform( cm, &still_running );
    do {
        int numfds = 0;
        int res = curl_multi_wait( cm, NULL, 0, MAX_WAIT_MSECS, &numfds );
        if ( res != CURLM_OK ) {
            fprintf( stderr, "error: curl_multi_wait() returned %d\n", res );
            return EXIT_FAILURE;
        }
        curl_multi_perform( cm, &still_running );
    } while ( still_running );

    while ( ( msg = curl_multi_info_read( cm, &msgs_left ) ) ) {
        if ( msg->msg == CURLMSG_DONE ) {
            eh = msg->easy_handle;
            if ( msg->data.result != CURLE_OK ) {
                fprintf( stderr, "CURL error code: %d\n", msg->data.result );
                curl_multi_remove_handle( cm, eh );
                curl_easy_cleanup( eh );
                continue;
            }
            http_status_code = 0;
            szUrl = NULL;
            curl_easy_getinfo( eh, CURLINFO_RESPONSE_CODE, &http_status_code );
            curl_easy_getinfo( eh, CURLINFO_PRIVATE, &szUrl );
            if ( http_status_code == 200 ) {
                printf( "200 OK for %s\n", szUrl );
            } else {
                fprintf( stderr, "GET of %s returned http status code %ld\n", szUrl, http_status_code );
            }
            curl_multi_remove_handle( cm, eh );
            curl_easy_cleanup( eh );
        } else {
            fprintf( stderr, "error: after curl_multi_info_read(), CURLMsg=%d\n", msg->msg );
        }
    }
    curl_multi_cleanup( cm );
    curl_global_cleanup();
    return 0;
}
```

- **`CURLOPT_PRIVATE` / `CURLINFO_PRIVATE`** let you attach any pointer to an easy handle and get it back later. Here it's the URL, so you know which transfer finished.
- **`curl_easy_getinfo( eh, CURLINFO_RESPONSE_CODE, &code )`** gets the HTTP status (200, 404, …). `CURLE_OK` only means the *transfer* worked; a 404 page still transfers fine.
- **Reusing a handle:** remove it from the multi handle, change its options, then add it again. If you keep adding new work as old work finishes, `still_running` may never reach 0, and that's fine.
- Each easy handle can have a **different callback**.
- **Scale:** thousands of connections in one multi handle.

## 3. cURL with `select()` (Not Recommended)

You *can* feed cURL's sockets to `select`. The lecture's advice is **don't**. But here's how:

```c
fd_set fdr, fdw, fde;
FD_ZERO( &fdr );  FD_ZERO( &fdw );  FD_ZERO( &fde );     /* your job */
int maxfd = -1;
curl_multi_fdset( cm, &fdr, &fdw, &fde, &maxfd );         /* cURL fills in the sets and the max fd */

long timeo;
curl_multi_timeout( cm, &timeo );                         /* in ms, as a long... */
if ( timeo < 0 ) {
    timeo = 980;                                          /* no timeout set: pick a default */
}
struct timeval timeout;
timeout.tv_sec = timeo / 1000;
timeout.tv_usec = ( timeo % 1000 ) * 1000;

/* curl_multi_perform must have STARTED the transfers before you select */
select( maxfd + 1, &fdr, &fdw, &fde, &timeout );
```

- **Start the transfers with `curl_multi_perform` before calling `select`.** Otherwise select waits for something that will never happen.
- After waking up, use `curl_multi_info_read` as before, and **repopulate** the sets and the timeout before the next `select`.
- `select` is limited by the size of the bitmask and doesn't scale. `curl_multi_wait` is better in pretty much every way.
- **`poll` with cURL?** Basically no. The cURL lead developer says to use `curl_multi_wait`.

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `curl_multi_init` | `<curl/curl.h>` | `CURLM *curl_multi_init( void )` | Create a multi handle. |
| `curl_multi_add_handle` | `<curl/curl.h>` | `CURLMcode curl_multi_add_handle( CURLM *cm, CURL *eh )` | Add an easy handle to the multi handle. |
| `curl_multi_perform` | `<curl/curl.h>` | `CURLMcode curl_multi_perform( CURLM *cm, int *still_running )` | Start or advance all transfers without blocking. Reports how many are still running. |
| `curl_multi_wait` | `<curl/curl.h>` | `CURLMcode curl_multi_wait( CURLM *cm, struct curl_waitfd extra[], unsigned extra_nfds, int timeout_ms, int *numfds )` | Block until there's activity or the timeout. |
| `curl_multi_info_read` | `<curl/curl.h>` | `CURLMsg *curl_multi_info_read( CURLM *cm, int *msgs_left )` | Next message about a handle (`CURLMSG_DONE`, plus result), or `NULL`. |
| `curl_multi_remove_handle` | `<curl/curl.h>` | `CURLMcode curl_multi_remove_handle( CURLM *cm, CURL *eh )` | Take a finished easy handle out. |
| `curl_multi_cleanup` | `<curl/curl.h>` | `CURLMcode curl_multi_cleanup( CURLM *cm )` | Destroy the multi handle. |
| `curl_easy_getinfo` | `<curl/curl.h>` | `CURLcode curl_easy_getinfo( CURL *eh, CURLINFO info, ... )` | Ask about a finished transfer: `CURLINFO_RESPONSE_CODE` (`long *`), `CURLINFO_PRIVATE` (`char **`). |
| `curl_multi_fdset` | `<curl/curl.h>` | `CURLMcode curl_multi_fdset( CURLM *cm, fd_set *r, fd_set *w, fd_set *e, int *max_fd )` | Fill `fd_set`s for use with `select`. |
| `curl_multi_timeout` | `<curl/curl.h>` | `CURLMcode curl_multi_timeout( CURLM *cm, long *timeout_ms )` | How long cURL would like you to wait at most. |

Options: `CURLOPT_PRIVATE`. Types: `CURLM`, `CURLMsg`, `CURLMcode`.

## Exercises

1. [ex1_multi_download.c](ex1_multi_download.c): download several pages at once with the multi interface, and report each one's status and size.
2. [ex2_sliding_window.c](ex2_sliding_window.c): work through a longer list of URLs, keeping at most a few transfers going at a time.
