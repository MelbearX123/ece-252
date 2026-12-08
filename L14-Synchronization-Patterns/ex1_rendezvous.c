/*
 * Lecture 14 — Exercise 1: Rendezvous
 *
 * GOAL
 *   Use semaphores so two threads "meet up": neither may continue past
 *   the meeting point until BOTH have reached it.
 *
 * WHAT'S PROVIDED
 *   Two threads, A and B. Each does a first step, then a second step.
 *   They take different amounts of time to reach the meeting point.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Both "step 1" lines must always print before either "step 2" line,
 *   no matter which thread arrives first.
 *
 * THINGS TO FIGURE OUT
 *   - How many semaphores do you need, and what should they start at?
 *   - Where does each thread post, and where does it wait? The lecture
 *     shows one ordering that deadlocks and one that works best.
 *   - Set the semaphores up before the threads start, and clean them up
 *     after the threads finish.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_rendezvous.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. Swap A_DELAY and B_DELAY. Does it still work?
 *   2. Make both threads WAIT first, then post. What happens, and what
 *      is it called?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define A_DELAY 1
#define B_DELAY 3

void *thread_a( void *arg ) {
    (void) arg;
    sleep( A_DELAY );
    printf( "A: step 1\n" );
    /* TODO */
    printf( "A: step 2\n" );
    return NULL;
}

void *thread_b( void *arg ) {
    (void) arg;
    sleep( B_DELAY );
    printf( "B: step 1\n" );
    /* TODO */
    printf( "B: step 2\n" );
    return NULL;
}

int main( void ) {
    pthread_t a, b;
    /* TODO */
    pthread_create( &a, NULL, thread_a, NULL );
    pthread_create( &b, NULL, thread_b, NULL );
    pthread_join( a, NULL );
    pthread_join( b, NULL );
    /* TODO */
    return 0;
}
