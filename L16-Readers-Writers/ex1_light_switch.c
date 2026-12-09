/*
 * Lecture 16 — Exercise 1: The Light Switch
 *
 * GOAL
 *   Implement the lecture's first readers-writers solution by hand:
 *   many readers at once, but a writer gets the record all to itself.
 *
 * WHAT'S PROVIDED
 *   A shared record with two fields. A writer always sets BOTH fields to
 *   the same value, but it takes a moment between the two, so a reader
 *   that looks halfway through sees them different: an inconsistent read.
 *   The harness counts inconsistent reads, and also records the largest
 *   number of readers that were reading at the same moment.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - inconsistent reads: 0, on every run
 *   - most readers at once: more than 1 (readers must NOT shut each
 *     other out; that would be plain mutual exclusion)
 *
 * STEPS
 *   1. Run it as-is. How many inconsistent reads?
 *   2. Add the light-switch solution using a pthread mutex and a
 *      semaphore. Only change the places marked TODO.
 *
 * THINGS TO FIGURE OUT
 *   - What does the writer need before it can write?
 *   - Which reader locks writers out, and which reader lets them back in?
 *   - The count of readers is shared. What protects it?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_light_switch.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. Readers keep arriving while the writer waits. Could the writer
 *      wait forever? What is that called?
 *   2. Why is it OK here to wait on a semaphore while holding the mutex?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define NUM_READERS 4
#define NUM_WRITERS 2
#define ROUNDS 200

struct record {
    int a;
    int b;
} shared = { 0, 0 };

/* ---- harness bookkeeping (already thread-safe; don't change) ---- */
pthread_mutex_t stats_lock = PTHREAD_MUTEX_INITIALIZER;
int reading_now = 0, most_reading = 0, inconsistent = 0;
void start_reading( void ) {
    pthread_mutex_lock( &stats_lock );
    if ( ++reading_now > most_reading ) most_reading = reading_now;
    pthread_mutex_unlock( &stats_lock );
}
void stop_reading( int ok ) {
    pthread_mutex_lock( &stats_lock );
    reading_now--;
    if ( !ok ) inconsistent++;
    pthread_mutex_unlock( &stats_lock );
}
/* ----------------------------------------------------------------- */

int readers = 0;
sem_t roomEmpty;
pthread_mutex_t mutex;

void *writer( void *arg ) {
    int id = *(int *) arg;
    for ( int i = 0; i < ROUNDS; i++ ) {
        sem_wait(&roomEmpty);
        shared.a = id * 1000 + i;
        usleep( 100 );                  /* halfway through the write... */
        shared.b = id * 1000 + i;
        sem_post(&roomEmpty);
        usleep( 500 );
    }
    return NULL;
}

void *reader( void *arg ) {
    (void) arg;
    for ( int i = 0; i < ROUNDS; i++ ) {
        pthread_mutex_lock(&mutex);
        readers++;
        if ( readers == 1 ) {
            sem_wait( &roomEmpty );
        }
        pthread_mutex_unlock(&mutex);
        start_reading();
        int a = shared.a;
        usleep( 100 );                  /* halfway through the read... */
        int b = shared.b;
        stop_reading( a == b );

        pthread_mutex_lock( &mutex );
        readers--;
        if ( readers == 0 ) {
            sem_post( &roomEmpty );
        }
        pthread_mutex_unlock( &mutex );
        
        usleep( 100 );
    }
    return NULL;
}

int main( void ) {
    pthread_t r[NUM_READERS], w[NUM_WRITERS];
    int ids[NUM_WRITERS];

    sem_init(&roomEmpty, 0, 1);
    pthread_mutex_init(&mutex, NULL);

    for ( int i = 0; i < NUM_WRITERS; i++ ) {
        ids[i] = i + 1;
        pthread_create( &w[i], NULL, writer, &ids[i] );
    }
    for ( int i = 0; i < NUM_READERS; i++ ) {
        pthread_create( &r[i], NULL, reader, NULL );
    }
    for ( int i = 0; i < NUM_WRITERS; i++ ) pthread_join( w[i], NULL );
    for ( int i = 0; i < NUM_READERS; i++ ) pthread_join( r[i], NULL );

    printf( "inconsistent reads: %d\n", inconsistent );
    printf( "most readers at once: %d\n", most_reading );

    sem_destroy(&roomEmpty);
    pthread_mutex_destroy(&mutex);
    return 0;
}
