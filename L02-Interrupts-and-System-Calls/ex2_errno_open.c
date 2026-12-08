/*
 * Lecture 2 — Exercise 2: When System Calls Fail
 *
 * GOAL
 *   System calls return -1 and set errno on failure. Turn that into a
 *   useful message instead of just "-1".
 *
 * WHAT THE PROGRAM SHOULD DO
 *   try_open(path) tries to open the file for reading and prints either
 *     OK   <path>
 *     FAIL <path>: <reason>
 *   main calls it on three paths:
 *     1. "ex2_errno_open.c"   (exists)
 *     2. "nosuchfile.txt"     (doesn't exist)
 *     3. "ex2_errno_open.c/x" (a file used as if it were a directory)
 *
 * THINGS TO FIGURE OUT
 *   - Which lecture function turns errno into a readable message?
 *   - Don't forget to close the file when it did open.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_errno_open.c -o ex2
 *   ./ex2
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

void try_open( const char *path );

int main( void ) {
    try_open("ex2_errno_open.c");
    try_open("nosuchfile.txt");
    try_open("ex2_errno_open.c/x");
    return 0;
}

void try_open( const char *path ) {
    int fd = open(path, O_RDONLY);
    if (fd == -1) {
        printf( "FAIL %s: %s\n", path, strerror( errno ) );
    } else {
        printf( "OK   %s\n", path );
        close( fd );
    }
}
