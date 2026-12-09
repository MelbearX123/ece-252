/*
 * Lecture 16 — Exercise 2: Readers-Writers Lock
 *
 * GOAL
 *   Solve Exercise 1's problem again, this time with the pthread
 *   readers-writers lock instead of building it yourself.
 *
 * WHAT'S PROVIDED
 *   The same harness as Exercise 1: writers set both fields of a shared
 *   record, readers check that the two fields match, and the harness
 *   counts inconsistent reads and the most readers reading at once.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - inconsistent reads: 0, on every run
 *   - most readers at once: more than 1
 *
 * THINGS TO FIGURE OUT
 *   - Which lock call does a reader use, and which does a writer use?
 *   - How many different unlock functions are there?
 *   - Set the lock up before the threads start; clean it up at the end.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_rwlock.c -o ex2
 *   ./ex2
 *
 * QUESTIONS
 *   1. Compare your code with Exercise 1. What did the rwlock hide?
 *   2. Change the READERS to use the write lock too. What happens to
 *      "most readers at once", and how long does it take (use time)?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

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

/* TODO: your rwlock */
pthread_rwlock_t rwlock;

void *writer( void *arg ) {
    int id = *(int *) arg;
    for ( int i = 0; i < ROUNDS; i++ ) {
        pthread_rwlock_wrlock(&rwlock);
        shared.a = id * 1000 + i;
        usleep( 100 );                  /* halfway through the write... */
        shared.b = id * 1000 + i;
        pthread_rwlock_unlock(&rwlock);
        usleep( 500 );
    }
    return NULL;
}

void *reader( void *arg ) {
    (void) arg;
    for ( int i = 0; i < ROUNDS; i++ ) {
        pthread_rwlock_rdlock(&rwlock);
        start_reading();
        int a = shared.a;
        usleep( 100 );                  /* halfway through the read... */
        int b = shared.b;
        stop_reading( a == b );
        pthread_rwlock_unlock(&rwlock);
        usleep( 100 );
    }
    return NULL;
}

int main( void ) {
    pthread_t r[NUM_READERS], w[NUM_WRITERS];
    int ids[NUM_WRITERS];

    pthread_rwlock_init(&rwlock, NULL);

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

    pthread_rwlock_destroy(&rwlock);
    return 0;
}
