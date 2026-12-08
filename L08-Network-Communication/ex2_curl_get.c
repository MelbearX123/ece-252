/*
 * Lecture 8 — Exercise 2: Download a Page with libcurl
 *
 * GOAL
 *   Use the easy interface: global init -> easy init -> setopt ->
 *   perform -> cleanup.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./ex2 <url>   downloads the page and prints
 *     downloaded <N> bytes
 *   (it does NOT print the page itself). On failure, print curl's
 *   error message instead.
 *
 * THINGS TO FIGURE OUT
 *   - libcurl calls YOUR write_cb every time a chunk of data arrives.
 *     curl fills in all four arguments. The last one, userdata, is
 *     whatever pointer you gave it with CURLOPT_WRITEDATA.
 *   - So: give curl a pointer to a counter in main, and have write_cb
 *     add each chunk's size to it.
 *   - What must write_cb return so curl knows it handled the chunk?
 *   - How do you turn a CURLcode into a readable message?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_curl_get.c -o ex2 -lcurl
 *   ./ex2 https://example.com/
 */

#include <stdio.h>
#include <curl/curl.h>

size_t write_cb( char *ptr, size_t size, size_t nmemb, void *userdata );

int main( int argc, char **argv ) {
    if ( argc != 2 ) {
        fprintf( stderr, "Usage: %s <url>\n", argv[0] );
        return 1;
    }
    /* TODO */
    return 0;
}

size_t write_cb( char *ptr, size_t size, size_t nmemb, void *userdata ) {
    /* TODO */
    (void) ptr; (void) size; (void) nmemb; (void) userdata;
    return 0;
}
