/*
 * Lecture 7 — Exercise 1: Greeting Server
 *
 * GOAL
 *   The server side of a TCP connection: socket -> bind -> listen -> accept.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Listen on PORT. Every time a client connects, send it
 *     Hello from the server!
 *   then hang up on that client and wait for the next one. Runs forever.
 *
 * THINGS TO FIGURE OUT
 *   - What kind of socket is TCP (family and type)?
 *   - bind needs an address struct: which family, which port, which
 *     address means "any interface"? What byte order do port and
 *     address have to be in?
 *   - accept gives you a NEW socket. Which one do you send on, and which
 *     one do you close after each client?
 *   - Check every call for -1 and perror on failure.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_greeting_server.c -o ex1
 *   ./ex1
 *   In a second terminal:   nc localhost 2520
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 2520

int main( void ) {
    /* TODO */
    return 0;
}
