/*
 * Lecture 14 — Exercise 2: Barrier
 *
 * GOAL
 *   Generalize the rendezvous to N threads: nobody gets past the barrier
 *   until every thread has arrived.
 *
 * WHAT'S PROVIDED
 *   N threads. Each one "works" for a different amount of time, prints
 *   that it arrived, and then prints that it passed the barrier.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   All N "arrived" lines print before ANY "passed" line, on every run.
 *   The barrier only needs to work once (not in a loop).
 *
 * THINGS TO FIGURE OUT
 *   - Threads need to count how many have arrived. That count is
 *     shared, so it needs protecting.
 *   - Where do threads wait, and who unlocks it?
 *   - If only ONE post happens, only one waiting thread gets through.
 *     How does the lecture's turnstile make sure everyone gets through?
 *   - Don't wait on the barrier while still holding the mutex.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_barrier.c -o ex2
 *   ./ex2
 *
 * QUESTIONS
 *   1. Remove the post that comes right after the wait (so the last
 *      thread posts once and that's it). What happens?
 *   2. Why couldn't you use this barrier twice in a loop?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define N 5

int count = 0;
/* TODO: semaphores */
sem_t barrier;
sem_t mutex;

void *worker( void *arg ) {
    int id = *(int *) arg;
    sleep( N - id );                 /* different threads arrive at different times */
    printf( "thread %d: arrived\n", id );

    /* TODO: barrier */
    sem_wait(&mutex);
    count++;
    sem_post(&mutex);
    if (count == N) {
        sem_post(&barrier);
    }
    sem_wait(&barrier);
    sem_post(&barrier);

    printf( "thread %d: passed the barrier\n", id );
    return NULL;
}

int main( void ) {
    pthread_t threads[N];
    int ids[N];
    sem_init(&mutex, 0, 1);
    sem_init(&barrier, 0, 0);
    for ( int i = 0; i < N; i++ ) {
        ids[i] = i;
        pthread_create( &threads[i], NULL, worker, &ids[i] );
    }
    for ( int i = 0; i < N; i++ ) {
        pthread_join( threads[i], NULL );
    }
    sem_destroy(&mutex);
    sem_destroy(&barrier);
    return 0;
}
