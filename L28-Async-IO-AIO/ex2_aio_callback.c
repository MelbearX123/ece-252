/*
 * Lecture 28 — Exercise 2: Callbacks on Completion
 *
 * GOAL
 *   Start two asynchronous reads at once, and have a callback function
 *   (run in its own thread by AIO) report each file as soon as it's read.
 *
 * WHAT'S PROVIDED
 *   A struct holding everything one read needs (its file name, fd, buffer
 *   and control block), and an empty callback.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./ex2 <file1> <file2>
 *   - Start an asynchronous read of each file, both at once.
 *   - Each time a read completes, the callback prints
 *       <file name>: <bytes> bytes, first line: <first line of the file>
 *   - main must not exit until BOTH callbacks have finished, and must not
 *     busy-wait. Then clean everything up.
 *
 * THINGS TO FIGURE OUT
 *   - Which sigevent settings make AIO run a function in a new thread?
 *   - The callback gets a union sigval, not a void *. How do you hand it
 *     a pointer to the right read_job_t?
 *   - How does main wait for two callbacks without spinning? (Lecture 13
 *     has a tool for "wait until someone tells me".)
 *   - Inside the callback, how do you get the byte count?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_aio_callback.c -o ex2 -lrt
 *   ./ex2 ex1_aio_read.c ex2_aio_callback.c
 *
 * QUESTIONS
 *   1. Which file's line prints first? Is it always the same?
 *   2. The lecture's example ends main with pthread_exit instead of
 *      waiting. Why does that keep the callback alive? Why is waiting
 *      better here?
 *   3. The callback is not a normal pthread start routine. How is its
 *      signature different?
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <aio.h>
#include <pthread.h>
#include <semaphore.h>

#define MAX_SIZE 4096

typedef struct {
    const char *name;
    int fd;
    char buffer[MAX_SIZE + 1];
    struct aiocb cb;
} read_job_t;

/* TODO: anything else shared */

void on_complete( union sigval value ) {
    /* TODO */
    (void) value;
}

int main( int argc, char **argv ) {
    if ( argc != 3 ) {
        printf( "Usage: %s <file1> <file2>\n", argv[0] );
        return 1;
    }
    read_job_t jobs[2];

    /* TODO */
    (void) jobs;

    return 0;
}
