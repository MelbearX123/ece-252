/*
 * Lecture 26 — Exercise 1: One Server, Two Ports, No Threads
 *
 * GOAL
 *   Use select() to wait on two listening sockets at once, and serve
 *   whichever one gets a connection, without blocking on either.
 *
 * WHAT'S PROVIDED
 *   make_listener( port ) does the Lecture 7 socket/bind/listen dance and
 *   returns a listening socket (or -1).
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Listen on PORT_A and PORT_B.
 *   - Whenever a client connects to either port, accept it, send it
 *       hello from port <port>
 *     and close that client.
 *   - If nothing happens for TIMEOUT_SEC seconds, print
 *       still waiting...
 *   - Keep going forever (Ctrl-C to quit).
 *
 * THINGS TO FIGURE OUT
 *   - What's nfds? (Not "2"!)
 *   - select changes your fd_set AND maybe your timeval. What do you have
 *     to do before EVERY call?
 *   - After select returns, how do you know which socket is ready? Could
 *     both be ready at once?
 *   - What do the return values -1, 0 and > 0 mean?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_select_two_ports.c -o ex1
 *   ./ex1
 *   In another terminal:
 *     nc localhost 2520
 *     nc localhost 2521
 *
 * QUESTIONS
 *   1. How would you do this with blocking accept() and no select?
 *      What would go wrong?
 *   2. Make the "serve" step slow (sleep(3) before sending). Connect to
 *      both ports quickly one after the other. What happens to the
 *      second connection while the first is being served?
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT_A 2520
#define PORT_B 2521
#define TIMEOUT_SEC 10

int make_listener( int port ) {
    int sock = socket( AF_INET, SOCK_STREAM, 0 );
    if ( sock == -1 ) {
        perror( "socket" );
        return -1;
    }
    int yes = 1;
    setsockopt( sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof( yes ) );  /* allow quick restarts */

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

int main( void ) {
    int sock_a = make_listener( PORT_A );
    int sock_b = make_listener( PORT_B );
    if ( sock_a == -1 || sock_b == -1 ) {
        return 1;
    }
    printf( "listening on %d and %d\n", PORT_A, PORT_B );

    int nfds =  1 + (sock_a > sock_b ? sock_a : sock_b);
    fd_set s;
    struct timeval tv;
    while (1) {
        tv.tv_sec = TIMEOUT_SEC;
        tv.tv_usec = 0;
        FD_ZERO(&s);
        FD_SET(sock_a, &s);
        FD_SET(sock_b, &s);
    
        int res = select(nfds, &s, NULL, NULL, &tv);
    
        if (res == -1) {
            printf("ERROR\n");
            break;
        } else if (res == 0) {
            printf("Still waiting\n");
        } else {
            if (FD_ISSET(sock_a, &s)) {
                printf("hello from port %d\n", PORT_A);
            }
            if (FD_ISSET(sock_b, &s)) {
                printf("hello from port %d\n", PORT_B);
            }
        }
    }
    return 0;
}
