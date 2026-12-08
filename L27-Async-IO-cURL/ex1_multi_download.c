/*
 * Lecture 27 — Exercise 1: Download Several Pages at Once
 *
 * GOAL
 *   Use the cURL multi interface to run several transfers at the same
 *   time in ONE thread, then report how each one went.
 *
 * WHAT'S PROVIDED
 *   A list of URLs, and a struct to keep per-transfer information (the
 *   URL and how many bytes came back). write_cb is the same idea as your
 *   Lecture 8 callback: add up the bytes.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Start a transfer for every URL, all at once.
 *   - While they're running, wait efficiently (no busy loop), and print
 *       still running: <n>
 *     each time round.
 *   - When they're all done, print one line per URL, e.g.
 *       200 OK   https://curl.se/            (13921 bytes)
 *       404      https://httpbin.org/status/404   (0 bytes)
 *       FAILED   https://nosuchhost.invalid/  (Couldn't resolve host name)
 *   - Clean up everything.
 *
 * THINGS TO FIGURE OUT
 *   - Each easy handle needs its OWN transfer_t, so the callback adds to
 *     the right counter. Which option passes it to the callback?
 *   - When a transfer finishes, you only get the easy handle back. How
 *     do you find its transfer_t again? (Look at CURLOPT_PRIVATE.)
 *   - Two different "it worked" checks: the transfer result (CURLcode),
 *     and the HTTP status code. What's the difference?
 *   - Remove each finished handle from the multi handle before cleaning
 *     it up.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_multi_download.c -o ex1 -lcurl
 *   ./ex1
 *
 * QUESTIONS
 *   1. Run  time ./ex1 . Then compare with the sum of the times curl
 *      takes for each URL on its own (time curl -s -o /dev/null <url>).
 *   2. How many times did "still running" print? Why isn't it the same
 *      every run?
 */

#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>

#define MAX_WAIT_MSECS ( 30 * 1000 )

const char *urls[] = {
    "https://curl.se/",
    "https://www.kernel.org/",
    "https://www.debian.org/",
    "https://www.python.org/",
    "https://httpbin.org/status/404",
    "https://nosuchhost.invalid/",
};
#define NUM_URLS ( sizeof( urls ) / sizeof( urls[0] ) )

typedef struct {
    const char *url;
    size_t bytes;
} transfer_t;

size_t write_cb( char *ptr, size_t size, size_t nmemb, void *userdata ) {
    (void) ptr;
    transfer_t *t = userdata;
    t->bytes += size * nmemb;
    return size * nmemb;
}

int main( void ) {
    transfer_t transfers[NUM_URLS];
    for ( size_t i = 0; i < NUM_URLS; i++ ) {
        transfers[i].url = urls[i];
        transfers[i].bytes = 0;
    }

    /* TODO */

    return 0;
}
