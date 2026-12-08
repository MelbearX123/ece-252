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

int main( void ) {
    /* TODO */
    return 0;
}
