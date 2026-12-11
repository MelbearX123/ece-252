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
    struct event_base *base = arg;

    if ( what & EV_TIMEOUT ) {
        printf( "(nothing typed for %d seconds)\n", TIMEOUT_SEC );
    }

    if ( what & EV_READ ) {
        char buf[BUF_SIZE];
        ssize_t n = read( fd, buf, BUF_SIZE - 1 );

        if ( n <= 0 ) {
            event_base_loopbreak( base );
            return;
        }
        buf[n] = '\0';
        if ( buf[n-1] == '\n' ) {
            buf[n-1] = '\0';
        }

        if ( strcmp( buf, "quit" ) == 0 ) {
            event_base_loopbreak( base );
        } else {
            printf( "you typed: %s\n", buf );
        }
    }
}

int main( void ) {
    struct event_base *base = event_base_new();
    printf("using backend: %s\n", event_base_get_method(base));
    struct event *ev1 = event_new(base, 0, EV_TIMEOUT | EV_READ | EV_PERSIST, on_stdin, (char *) "Event");

    struct timeval five = {TIMEOUT_SEC, 0};
    event_add(ev1, &five);
    event_base_dispatch(base);

    event_free(ev1);
    event_base_free(base);
    printf( "bye\n" );
    libevent_global_shutdown();
    return 0;
}
