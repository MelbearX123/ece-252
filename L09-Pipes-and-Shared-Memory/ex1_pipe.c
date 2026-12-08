/*
 * Lecture 9 — Exercise 1: Parent-to-Child Pipe
 *
 * GOAL
 *   Use pipe() + fork() to send a message from parent to child.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   The parent sends the string "Greetings" through a pipe. The child
 *   reads it and prints   child read: Greetings
 *
 * THINGS TO FIGURE OUT
 *   - Make the pipe before or after fork? Why?
 *   - Each side should close the end it doesn't use. Which end does
 *     each process close?
 *   - The child is going to printf what it reads. How many bytes should
 *     the parent write so the child gets a proper C string?
 *   - The parent should wait for the child at the end.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_pipe.c -o ex1
 *   ./ex1
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#define BUFFER_SIZE 25
#define READ_END 0
#define WRITE_END 1

int main( void ) {
    /* TODO */
    return 0;
}
