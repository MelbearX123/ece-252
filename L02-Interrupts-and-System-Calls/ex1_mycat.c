/*
 * Lecture 2 — Exercise 1: mycat
 *
 * GOAL
 *   Use the raw system calls open/read/close (not fopen) to print a file.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./mycat <file>   prints the whole file to the screen.
 *   If the file can't be opened, print "mycat: cannot open <file>" and
 *   exit with status 1.
 *
 * THINGS TO FIGURE OUT
 *   - What does open return when it fails?
 *   - read gives you raw bytes, not a C string. What do you need to add
 *     before you can printf the buffer?
 *   - read may give you less than you asked for. How do you know when
 *     you've reached the end of the file?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_mycat.c -o mycat
 *   ./mycat ex1_mycat.c
 *   ./mycat nosuchfile
 *
 * QUESTIONS
 *   Why should you read at most BUF_SIZE - 1 bytes at a time?
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define BUF_SIZE 256

int main( int argc, char **argv ) {
    if ( argc != 2 ) {
        fprintf( stderr, "Usage: %s <file>\n", argv[0] );
        return 1;
    }

    /* TODO */

    return 0;
}
