/*
 * Lecture 10 — Exercise 1: Hello, Threads
 *
 * GOAL
 *   Start several threads, give each one its own number, and wait for
 *   all of them to finish.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Start N threads that all run worker().
 *   - Each thread should know which one it is (0 to N-1) and print a
 *     greeting that includes its number.
 *   - main must not finish until every thread has finished. Once they
 *     have, main prints a final message.
 *
 * THINGS TO FIGURE OUT
 *   - worker() takes a single void * argument. How do you get a thread's
 *     number to it through that?
 *   - Wherever you store each thread's number, it has to stay valid
 *     until that thread has read it.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_hello_threads.c -o ex1
 *   ./ex1       (run it a few times: is the order always the same?)
 *
 * QUESTIONS
 *   1. Why can't you just pass every thread the address of the loop
 *      counter? Try it and see what numbers get printed.
 *   2. What happens if main returns without waiting for the threads?
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define N 4

void *worker( void *arg );

int main( void ) {
    /* TODO */
    return 0;
}

void *worker( void *arg ) {
    /* TODO */
    (void) arg;
    return NULL;
}
