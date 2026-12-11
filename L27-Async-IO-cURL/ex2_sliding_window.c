/*
 * Lecture 27 — Exercise 2: A Sliding Window of Transfers
 *
 * GOAL
 *   Work through a long list of URLs while keeping AT MOST MAX_ACTIVE
 *   transfers in progress at once. Whenever one finishes, start the next.
 *
 * WHAT'S PROVIDED
 *   The URL list and a write callback that throws the data away.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Start the first MAX_ACTIVE transfers.
 *   - Each time a transfer finishes, print
 *       done: <url> (HTTP <code>)      or      failed: <url> (<reason>)
 *     clean it up, and start the next URL in the list (if any are left),
 *     printing   started: <url>
 *   - Stop when every URL has been handled. Never have more than
 *     MAX_ACTIVE running.
 *
 * THINGS TO FIGURE OUT
 *   - In the lecture's example, messages are only read AFTER everything
 *     finished. Here you need to read them INSIDE the loop, each time
 *     round, so you notice transfers finishing as they go.
 *   - Adding a new easy handle to the multi handle while others are
 *     running is fine. What do you call so the new one actually starts?
 *   - With new work being added, what's the right condition to keep
 *     looping? (still_running alone isn't enough: think about the moment
 *     right after the last running transfer finishes but before you've
 *     added the next one.)
 *   - Write a helper that creates, configures and adds one easy handle.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_sliding_window.c -o ex2 -lcurl
 *   ./ex2
 *
 * QUESTIONS
 *   1. Set MAX_ACTIVE to 1. How does the output order and total time
 *      change? What about MAX_ACTIVE = 8?
 *   2. Why might a real program (like a web crawler) want a limit at all,
 *      instead of starting everything at once?
 */

#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>

#define MAX_ACTIVE 3
#define MAX_WAIT_MSECS ( 30 * 1000 )

const char *urls[] = {
    "https://curl.se/",
    "https://www.kernel.org/",
    "https://httpbin.org/get",
    "https://httpbin.org/delay/2",
    "https://uwaterloo.ca/",
    "https://www.debian.org/",
    "https://www.python.org/",
    "https://httpbin.org/status/404",
};
#define NUM_URLS ( (int) ( sizeof( urls ) / sizeof( urls[0] ) ) )

size_t discard_cb( char *ptr, size_t size, size_t nmemb, void *userdata ) {
    (void) ptr;
    (void) userdata;
    return size * nmemb;
}

static CURL *add_transfer( CURLM *cm, const char *url ) {
    CURL *eh = curl_easy_init();
    if ( !eh ) {
        return NULL;
    }
    curl_easy_setopt( eh, CURLOPT_URL, url );
    curl_easy_setopt( eh, CURLOPT_HEADER, 0L );
    curl_easy_setopt( eh, CURLOPT_WRITEFUNCTION, discard_cb );
    curl_easy_setopt( eh, CURLOPT_WRITEDATA, NULL );
    curl_easy_setopt( eh, CURLOPT_PRIVATE, url );
    curl_multi_add_handle( cm, eh );
    return eh;
}

int main( void ) {
    CURLM *cm = NULL;
    int still_running = 0;
    int msgs_left = 0;
    int next_idx = 0;
    int completed = 0;
    CURLMsg *m = NULL;

    curl_global_init(CURL_GLOBAL_ALL);
    cm = curl_multi_init();

    while ( next_idx < MAX_ACTIVE && next_idx < NUM_URLS ) {
        if ( add_transfer( cm, urls[next_idx] ) != NULL ) {
            printf( "started: %s\n", urls[next_idx] );
            next_idx++;
        }
    }

    curl_multi_perform(cm, &still_running);

    do {
        /* 1. sleep until one of the transfers has activity (or timeout) */
        int numfds = 0;
        CURLMcode res = curl_multi_wait(cm, NULL, 0, MAX_WAIT_MSECS, &numfds);
        if (res != CURLM_OK) {
            fprintf(stderr, "error: curl_multi_wait() returned %d\n", res);
            break;
        }

        /* 2. move the transfers along (this also starts newly added ones) */
        curl_multi_perform(cm, &still_running);

        /* 3. handle anything that finished, and refill the window */
        while ((m = curl_multi_info_read(cm, &msgs_left))) {
            if (m->msg == CURLMSG_DONE) {
                CURL *done_eh = m->easy_handle;
                const char *url = NULL;
                curl_easy_getinfo(done_eh, CURLINFO_PRIVATE, &url);

                if (m->data.result == CURLE_OK) {
                    long status = 0;
                    curl_easy_getinfo(done_eh, CURLINFO_RESPONSE_CODE, &status);
                    printf( "done: %s (HTTP %ld)\n", url ? url : "", status );
                } else {
                    printf( "failed: %s (%s)\n",
                        url ? url : "",
                        curl_easy_strerror( m->data.result ) );
                }

                curl_multi_remove_handle( cm, done_eh );
                curl_easy_cleanup( done_eh );
                completed++;

                if (next_idx < NUM_URLS) {
                    if (add_transfer( cm, urls[next_idx] ) != NULL) {
                        printf( "started: %s\n", urls[next_idx] );
                        next_idx++;
                        curl_multi_perform( cm, &still_running );
                    }
                }
            }
        }
    } while (completed < NUM_URLS);

    curl_multi_cleanup(cm);
    curl_global_cleanup();
    return 0;
}
