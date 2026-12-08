/*
 * Lecture 24 — Exercise 2: A File as a Lock
 *
 * GOAL
 *   Protect a shared counter using nothing but a file and the atomic
 *   rename() call, like the lecture example.
 *
 * WHAT'S PROVIDED
 *   NUM_THREADS threads each add 1 to shared, INCREMENTS times. main
 *   prints expected vs. actual.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - At the start, main creates the lock file LOCK_NAME. If it already
 *     exists, print an error and stop (another copy might be running).
 *   - lock() keeps trying until it gets the lock; unlock() gives it back.
 *     Both use rename between LOCK_NAME and LOCKED_NAME.
 *   - The total is correct on every run.
 *   - At the end, main removes the lock file so the next run can start.
 *
 * THINGS TO FIGURE OUT
 *   - Which open flags make creation fail if the file already exists?
 *   - What does rename return when the file you're renaming isn't there
 *     (because someone else already renamed it)?
 *   - Which name should the file have when the lock is free?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_lock_file.c -o ex2
 *   ./ex2
 *   ls          (no lock file should be left behind)
 *
 * QUESTIONS
 *   1. Run it without calling lock()/unlock(). What happens to the total?
 *   2. Is a thread waiting for the lock blocked, or busy-waiting?
 *   3. Press Ctrl-C while it's running, then run it again. What happens,
 *      and why? How does git deal with the same problem (index.lock)?
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>

#define NUM_THREADS 4
#define INCREMENTS 2000
#define LOCK_NAME "counter.lock"
#define LOCKED_NAME "counter.locked"

int shared = 0;

void lock( void ) {
    /* TODO */
}

void unlock( void ) {
    /* TODO */
}

void *worker( void *arg ) {
    (void) arg;
    for ( int i = 0; i < INCREMENTS; i++ ) {
        lock();
        shared++;
        unlock();
    }
    return NULL;
}

int main( void ) {
    /* TODO: create the lock file */

    pthread_t threads[NUM_THREADS];
    for ( int i = 0; i < NUM_THREADS; i++ ) {
        pthread_create( &threads[i], NULL, worker, NULL );
    }
    for ( int i = 0; i < NUM_THREADS; i++ ) {
        pthread_join( threads[i], NULL );
    }
    printf( "expected %d, got %d\n", NUM_THREADS * INCREMENTS, shared );

    /* TODO: clean up */
    return 0;
}
