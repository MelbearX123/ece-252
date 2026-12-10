/*
 * Lecture 21 — Exercise 1: Barrier with a Condition Variable
 *
 * GOAL
 *   Redo Lecture 14's barrier using a condition variable: the last
 *   thread to arrive wakes everyone else with ONE broadcast.
 *
 * WHAT'S PROVIDED
 *   N threads that each "work" for a different time, print that they've
 *   arrived, call barrier(), then print that they've passed.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   All N "arrived" lines print before ANY "passed" line, every run.
 *
 * THINGS TO FIGURE OUT
 *   - What do you need besides the count? (A condition variable is
 *     never used on its own.)
 *   - What does pthread_cond_wait do with the mutex while it sleeps,
 *     and when does it get it back?
 *   - Who broadcasts, and who waits?
 *   - Wrap the wait in a loop that re-checks the condition. Why is that
 *     safer than a plain if?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_cond_barrier.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. The lecture's slide version has  while ( ... ) { ... } else { ... }.
 *      Why doesn't that compile?
 *   2. Change broadcast to signal. What happens, and why?
 *   3. Thread 0 arrives last here. What would happen if the last thread
 *      signalled BEFORE anyone was waiting? Does your code have that
 *      problem? Why not?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define N 5

int count = 0;
pthread_mutex_t mutex;
pthread_cond_t cv;

void barrier( void ) {
    pthread_mutex_lock(&mutex);
    count++;
    if (count == N) {
        pthread_cond_broadcast(&cv);
    } else {
        while(count < N) {
            pthread_cond_wait(&cv, &mutex);
        }
    }
    pthread_mutex_unlock(&mutex);
}

void *worker( void *arg ) {
    int id = *(int *) arg;
    sleep( N - id );
    printf( "thread %d: arrived\n", id );
    barrier();
    printf( "thread %d: passed the barrier\n", id );
    return NULL;
}

int main( void ) {
    pthread_t threads[N];
    int ids[N];
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&cv, NULL);
    for ( int i = 0; i < N; i++ ) {
        ids[i] = i;
        pthread_create( &threads[i], NULL, worker, &ids[i] );
    }
    for ( int i = 0; i < N; i++ ) {
        pthread_join( threads[i], NULL );
    }
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cv);
    return 0;
}
