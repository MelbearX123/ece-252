/*
 * Lecture 26 — Exercise 2: poll() the Keyboard and a Socket
 *
 * GOAL
 *   Use poll() to wait on two very different things at once (the
 *   keyboard and a listening socket) with a timeout.
 *
 * WHAT'S PROVIDED
 *   make_listener( port ) from Exercise 1.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Loop until the user types "quit":
 *   - If the user types a line, print   you typed: <line>
 *   - If a client connects to PORT, accept it, send it
 *       hello from the poll server
 *     close it, and print   served a client
 *   - If nothing happens for TIMEOUT_MS milliseconds, print
 *       still waiting...
 *   Then close the listening socket and exit.
 *
 * THINGS TO FIGURE OUT
 *   - Standard input is just file descriptor 0. You can poll it like a
 *     socket.
 *   - What goes in each struct pollfd? Which field do YOU set and which
 *     one does the kernel fill in?
 *   - How do you test whether a particular event happened?
 *   - Unlike select, do you need to rebuild anything before each call?
 *   - Reading a line from fd 0: read() gives raw bytes (Lecture 2).
 *     What do you add before printing? Strip the newline before
 *     comparing with "quit".
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_poll_stdin_socket.c -o ex2
 *   ./ex2               (type some lines; try "quit")
 *   In another terminal:   nc localhost 2522
 *
 * QUESTIONS
 *   1. What's the timeout unit for poll? For select?
 *   2. Press Ctrl-D instead of typing quit. What does read() return on
 *      fd 0, and what should your program do about it?
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 2522
#define TIMEOUT_MS 5000
#define BUF_SIZE 256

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

int main( void ) {
    int listener = make_listener( PORT );
    if ( listener == -1 ) {
        return 1;
    }
    printf( "listening on %d; type lines, or \"quit\"\n", PORT );

    /* TODO */
    struct pollfd pollfds[2];
    pollfds[0].fd = 0;
    pollfds[0].events = POLLIN;
    pollfds[1].fd = listener;
    pollfds[1].events = POLLIN;
    int timeout = TIMEOUT_MS;
    while (1) {
        int res = poll(pollfds, 2, timeout);
        if (res == -1) {
            printf("Error\n");
            break;
        } else if (res == 0) {
            printf("Still waiting...\n");
        } else {
            if (pollfds[0].revents & POLLIN) {
                // the keyboard has something
                char buf[BUF_SIZE];
                ssize_t n = read(0, buf, BUF_SIZE - 1);
                if (n <= 0) {
                    break;
                }
                buf[n] = '\0';
                if (buf[n-1] == '\n') {
                    buf[n-1] = '\0';
                }

                if (strcmp(buf, "quit") == 0) {
                    break;
                }
                printf("You typed: %s\n", buf);

            }
            if (pollfds[1].revents & POLLIN) {
                // a client is connecting
                int fd = accept(listener, NULL, NULL);
                if (fd != -1) {
                    char *msg = "hello from the poll server\n";
                    write(fd, msg, strlen(msg));
                    close(fd);
                }
                printf("Served a client\n");
            }
        }
    }

    close( listener );
    return 0;
}
