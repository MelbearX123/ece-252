/*
 * Lecture 15 — Exercise 2: Many Producers, Many Consumers
 *
 * GOAL
 *   Extend the bounded buffer to several producers and several consumers
 *   that all share ONE buffer and ONE pair of indices.
 *
 * WHAT'S PROVIDED
 *   NUM_PRODUCERS producers each put ITEMS_PER_PRODUCER items into the
 *   buffer. Every item is the number 1. NUM_CONSUMERS consumers take
 *   items out and each one adds up what it took. main adds up all the
 *   consumers' totals at the end.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   The grand total always equals NUM_PRODUCERS * ITEMS_PER_PRODUCER,
 *   and the program always finishes (no hang).
 *
 * STEPS
 *   1. Add ONLY the two counting semaphores from Exercise 1 first. Run it
 *      several times. Is the total right? What's going wrong?
 *   2. Then add a pthread mutex to fix it.
 *
 * THINGS TO FIGURE OUT
 *   - pindex and cindex are now shared. Which lines touch shared data?
 *   - In which ORDER do you wait on the semaphore and lock the mutex?
 *     The lecture shows one order that can deadlock.
 *   - Keep the critical section as small as possible.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_many_producers.c -o ex2
 *   ./ex2
 *
 * QUESTIONS
 *   1. In step 1, how can a consumer end up with a 0 or count the same
 *      slot twice?
 *   2. Swap your order so the mutex is locked BEFORE waiting on the
 *      semaphore. Does it hang? Does it hang every time? Explain.
 */

#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#define BUFFER_SIZE 4
#define NUM_PRODUCERS 4
#define NUM_CONSUMERS 4
#define ITEMS_PER_PRODUCER 100000
#define ITEMS_PER_CONSUMER ( NUM_PRODUCERS * ITEMS_PER_PRODUCER / NUM_CONSUMERS )

int buffer[BUFFER_SIZE];
int pindex = 0;
int cindex = 0;
/* TODO: semaphores and mutex */
sem_t full;
sem_t empty;
sem_t mutex;

void *producer( void *arg ) {
    (void) arg;
    for ( int i = 0; i < ITEMS_PER_PRODUCER; i++ ) {
        sem_wait(&empty);
        sem_wait(&mutex);
        buffer[pindex] = 1;
        pindex = ( pindex + 1 ) % BUFFER_SIZE;
        sem_post(&mutex);
        sem_post(&full);
    }
    return NULL;
}

void *consumer( void *arg ) {
    long *total = arg;
    for ( int i = 0; i < ITEMS_PER_CONSUMER; i++ ) {
        sem_wait(&full);
        sem_wait(&mutex);
        int item = buffer[cindex];
        buffer[cindex] = 0;
        cindex = ( cindex + 1 ) % BUFFER_SIZE;
        sem_post(&mutex);
        sem_post(&empty);
        *total += item;
    }
    return NULL;
}

int main( void ) {
    pthread_t producers[NUM_PRODUCERS];
    pthread_t consumers[NUM_CONSUMERS];
    long totals[NUM_CONSUMERS] = { 0 };

    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);
    sem_init(&mutex, 0, 1);

    for ( int i = 0; i < NUM_PRODUCERS; i++ ) {
        pthread_create( &producers[i], NULL, producer, NULL );
    }
    for ( int i = 0; i < NUM_CONSUMERS; i++ ) {
        pthread_create( &consumers[i], NULL, consumer, &totals[i] );
    }
    for ( int i = 0; i < NUM_PRODUCERS; i++ ) {
        pthread_join( producers[i], NULL );
    }
    long grand = 0;
    for ( int i = 0; i < NUM_CONSUMERS; i++ ) {
        pthread_join( consumers[i], NULL );
        grand += totals[i];
    }
    printf( "expected %d, got %ld\n", NUM_PRODUCERS * ITEMS_PER_PRODUCER, grand );

    sem_destroy(&empty);
    sem_destroy(&full);
    sem_destroy(&mutex);
    return 0;
}
