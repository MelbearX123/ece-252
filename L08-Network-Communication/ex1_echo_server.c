/*
 * Lecture 8 — Exercise 1: Echo Server
 *
 * GOAL
 *   Use recv() and send(), and handle recv returning 0 (client left).
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Listen on PORT (same setup as Lecture 7 ex1) and accept ONE client.
 *   Whatever the client sends, send the same bytes straight back.
 *   When the client disconnects, print "client hung up", close
 *   everything and exit.
 *
 * THINGS TO FIGURE OUT
 *   - recv has three kinds of return value. What does each mean?
 *   - How many bytes should you send back — BUF_SIZE, or something else?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_echo_server.c -o ex1
 *   ./ex1
 *   In a second terminal:   nc localhost 2520    (type lines, Ctrl-C to quit)
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 2520
#define BUF_SIZE 1024

int main( void ) {
    /* TODO */
    return 0;
}
