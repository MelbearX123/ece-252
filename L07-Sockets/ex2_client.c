/*
 * Lecture 7 — Exercise 2: Client
 *
 * GOAL
 *   The client side: getaddrinfo -> socket -> connect.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Connect to the ex1 server on localhost port 2520, receive its greeting,
 *   print   server says: <greeting>   and exit cleanly.
 *
 * THINGS TO FIGURE OUT
 *   - getaddrinfo takes "hints" (what kind of answer you want) and gives
 *     you back a result list. Which hint fields matter for IPv4 TCP?
 *     What should the rest of hints be set to?
 *   - The result has everything socket() and connect() need.
 *   - recv gives raw bytes. What do you add before printing?
 *   - Two things to clean up at the end.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_client.c -o ex2
 *   Start ex1 in one terminal, then run ./ex2 in another.
 *
 * QUESTIONS
 *   Run ./ex2 with the server stopped. What error do you get?
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

int main( void ) {
    struct addrinfo hints;
    struct addrinfo *res;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo("localhost", "2520", &hints, &res);
    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    connect(sockfd, res->ai_addr, res->ai_addrlen);

    char buf[64];
    ssize_t bytes_received = recv(sockfd, buf, sizeof(buf) -1, 0);
    if (bytes_received >= 0) {
        buf[bytes_received] = '\0';
        buf[strcspn( buf, "\r\n" )] = '\0';
        printf("server says: %s\n", buf);
    }
    close(sockfd);
    freeaddrinfo(res);
    return 0;
}
