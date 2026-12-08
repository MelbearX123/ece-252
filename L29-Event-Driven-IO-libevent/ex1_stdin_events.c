/*
 * Lecture 29 — Exercise 1: Keyboard Events
 *
 * GOAL
 *   Write your first event-driven program: create an event base, register
 *   ONE event with a callback, and let libevent's loop call you.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Print which backend method libevent picked.
 *   - Every time you type a line, the callback prints   you typed: <line>
 *   - If you type nothing for TIMEOUT_SEC seconds, the callback prints
 *       (nothing typed for 5 seconds)
 *   - Typing "quit" (or pressing Ctrl-D) stops the event loop.
 *   - main then frees everything it created and prints "bye".
 *
 * THINGS TO FIGURE OUT
 *   - Standard input is file descriptor 0.
 *   - Which "what" flags do you need? The event has to fire more than
 *     once, AND you want to hear about timeouts.
 *   - Where does the timeout go: in event_new or in event_add?
 *   - In the callback, how do you tell a timeout apart from a read?
 *   - To stop the loop from inside the callback, the callback needs the
 *     event base. How do you get it there? (Look at the last argument of
 *     event_new.)
 *   - read() gives raw bytes (Lecture 2). What do you add before printing?
 *     Strip the newline before comparing with "quit".
 *
 * COMPILE / RUN
 *   sudo apt install libevent-dev     (once)
 *   gcc -Wall -Wextra -g ex1_stdin_events.c -o ex1 -levent
 *   ./ex1
 *
 * QUESTIONS
 *   1. Remove EV_PERSIST. What happens after the first line you type?
 *   2. Compare with Lecture 26 Exercise 2 (poll). What did you NOT have to
 *      write here?
 *   3. What's the difference between event_base_loopbreak and
 *      event_base_loopexit?
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <event2/event.h>

#define TIMEOUT_SEC 5
#define BUF_SIZE 256

void on_stdin( evutil_socket_t fd, short what, void *arg ) {
    /* TODO */
    (void) fd; (void) what; (void) arg;
}

int main( void ) {
    /* TODO */
    printf( "bye\n" );
    return 0;
}
