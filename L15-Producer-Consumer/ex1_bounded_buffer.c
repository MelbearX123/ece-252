/*
 * Lecture 15 — Exercise 1: Bounded Buffer
 *
 * GOAL
 *   Make one producer and one consumer share a small circular buffer
 *   safely, with the producer blocking when it's full and the consumer
 *   blocking when it's empty. No busy-waiting.
 *
 * WHAT'S PROVIDED
 *   The buffer and the code that puts items in and takes them out.
 *   The producer puts 1, 2, ..., NUM_ITEMS into the buffer. The consumer
 *   takes NUM_ITEMS items out, prints each one, and adds them up.
 *   Right now there's no synchronization at all.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   The consumer prints 1 to NUM_ITEMS in order, with nothing missing or
 *   repeated, and the total is 210.
 *
 * STEPS
 *   1. Run it as-is a few times. What does the consumer print? Why?
 *   2. Add synchronization so it's correct on every run.
 *
 * THINGS TO FIGURE OUT
 *   - The lecture uses two counting semaphores. What does each one
 *     count, and what does each one start at?
 *   - Which side waits on which, and which side posts which?
 *   - With exactly ONE producer and ONE consumer, do you need a mutex?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_bounded_buffer.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. BUFFER_SIZE is only 5 but 20 items get through. How?
 *   2. Make the consumer slow (add usleep( 100000 ) in its loop). Now
 *      what's the producer doing most of the time?
 */

#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#define BUFFER_SIZE 5
#define NUM_ITEMS 20

int buffer[BUFFER_SIZE];
sem_t empty;
sem_t full;

void *producer( void *arg ) {
    (void) arg;
    int pindex = 0;
    for ( int i = 1; i <= NUM_ITEMS; i++ ) {
        sem_wait(&empty);
        buffer[pindex] = i;
        pindex = ( pindex + 1 ) % BUFFER_SIZE;
        sem_post(&full);
    }
    return NULL;
}

void *consumer( void *arg ) {
    (void) arg;
    int cindex = 0;
    int total = 0;
    for ( int i = 0; i < NUM_ITEMS; i++ ) {
        sem_wait(&full);
        int item = buffer[cindex];
        buffer[cindex] = 0;
        cindex = ( cindex + 1 ) % BUFFER_SIZE;
        sem_post(&empty);
        printf( "consumed %d\n", item );
        total += item;
    }
    printf( "total = %d (should be %d)\n", total, NUM_ITEMS * ( NUM_ITEMS + 1 ) / 2 );
    return NULL;
}

int main( void ) {
    pthread_t prod, con;
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);
    pthread_create( &prod, NULL, producer, NULL );
    pthread_create( &con, NULL, consumer, NULL );
    pthread_join( prod, NULL );
    pthread_join( con, NULL );
    sem_destroy(&empty);
    sem_destroy(&full);
    return 0;
}
