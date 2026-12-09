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
    int socketfd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server_addr;
    memset( &server_addr, 0, sizeof( server_addr ) );
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(2520);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    bind(socketfd, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(socketfd, 5);


    int clientfd = accept( socketfd, NULL, NULL );

    char buf[BUF_SIZE];
    while ( 1 ) {
        ssize_t bytes_received = recv(clientfd, buf, sizeof( buf ), 0);
        if ( bytes_received < 0 ) {
            perror("recv");
            break;
        }
        if (bytes_received == 0) {
            printf("client hung up\n");
            break;
        }

        ssize_t sent = 0;
        while ( sent < bytes_received ) {
            ssize_t n = send(clientfd, buf + sent, (size_t)(bytes_received - sent ), 0);
            if (n < 0) {
                perror("send");
                break;
            }
            sent += n;
        }
    }
    close(clientfd);
    close(socketfd);
    return 0;
}
