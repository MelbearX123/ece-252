/*
 * Lecture 29 — Exercise 2: Two-Port Server with libevent
 *
 * GOAL
 *   Rewrite Lecture 26 Exercise 1 (one server, two ports, select) in the
 *   event-driven style: one event per listening socket, and a callback
 *   that serves whichever one fired.
 *
 * WHAT'S PROVIDED
 *   make_listener( port ), the same as Lecture 26.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Listen on PORT_A and PORT_B.
 *   - Whenever a client connects to either port, accept it, send
 *       hello from port <port>
 *     and close that client.
 *   - After MAX_CLIENTS clients in total have been served, stop the
 *     event loop, clean everything up, and exit.
 *
 * THINGS TO FIGURE OUT
 *   - Can ONE callback function serve both ports? How does it know which
 *     port it's serving? (Two things reach the callback: the fd, and
 *     your arg.)
 *   - Which "what" flags does a listening socket need, so it keeps
 *     accepting?
 *   - The count of clients served is shared by both events. Do you need
 *     a lock? (How many threads run callbacks here?)
 *   - How does a callback stop the loop?
 *   - Free the events, then the base.
 *
 * COMPILE / RUN
 *   sudo apt install libevent-dev     (once)
 *   gcc -Wall -Wextra -g ex2_event_server.c -o ex2 -levent
 *   ./ex2
 *   In another terminal:
 *     nc localhost 2520
 *     nc localhost 2521
 *
 * QUESTIONS
 *   1. Compare with your select version. What bookkeeping disappeared?
 *   2. Which backend does libevent use on your machine? Why does that
 *      matter if the server had 10,000 clients instead of 2 ports?
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <event2/event.h>

#define PORT_A 2520
#define PORT_B 2521
#define MAX_CLIENTS 4

int make_listener( int port ) {
    int sock = socket( AF_INET, SOCK_STREAM, 0 );
    if ( sock == -1 ) {
        perror( "socket" );
        return -1;
    }
    int yes = 1;
    setsockopt( sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof( yes ) );

    struct sockaddr_in addr;
    memset( &addr, 0, sizeof( addr ) );
    addr.sin_family = AF_INET;
    addr.sin_port = htons( port );
    addr.sin_addr.s_addr = htonl( INADDR_ANY );
    if ( bind( sock, (struct sockaddr *) &addr, sizeof( addr ) ) == -1 ) {
        perror( "bind" );
        return -1;
    }
    if ( listen( sock, 5 ) == -1 ) {
        perror( "listen" );
        return -1;
    }
    return sock;
}

struct event_base *base;
int served = 0;
int port_a = PORT_A;
int port_b = PORT_B;

void on_connect( evutil_socket_t fd, short what, void *arg ) {
    (void) what;
    int port = *(int *) arg;

    int client = accept( fd, NULL, NULL );
    if ( client == -1 ) {
        perror( "accept" );
        return;
    }

    char msg[64];
    int len = sprintf( msg, "hello from port %d\n", port );
    write( client, msg, len );
    close( client );

    served++;
    printf( "served client %d on port %d\n", served, port );
    if ( served >= MAX_CLIENTS ) {
        event_base_loopbreak( base );
    }
}

int main( void ) {
    int sock_a = make_listener( PORT_A );
    int sock_b = make_listener( PORT_B );
    if ( sock_a == -1 || sock_b == -1 ) {
        return 1;
    }

    base = event_base_new();
    printf( "using backend: %s\n", event_base_get_method( base ) );

    struct event *ev_a = event_new( base, sock_a, EV_READ | EV_PERSIST, on_connect, &port_a );
    struct event *ev_b = event_new( base, sock_b, EV_READ | EV_PERSIST, on_connect, &port_b );
    event_add( ev_a, NULL );
    event_add( ev_b, NULL );

    event_base_dispatch( base );

    event_free( ev_a );
    event_free( ev_b );
    event_base_free( base );

    close( sock_a );
    close( sock_b );
    return 0;
}
