/*
 * Lecture 21 — Exercise 2: Atomic Counter
 *
 * GOAL
 *   Fix Lecture 10's racing counter two ways (with a mutex, and with a
 *   GCC atomic built-in) and compare how fast each one is.
 *
 * WHAT'S PROVIDED
 *   Two threads each add 1 to counter ITERATIONS times, and main prints
 *   expected vs. actual. You pick the version on the command line:
 *     ./ex2 race      plain counter++ (already written: wrong answer)
 *     ./ex2 mutex     protect the increment with a pthread mutex
 *     ./ex2 atomic    use a GCC __sync built-in instead of a lock
 *
 * WHAT THE PROGRAM SHOULD DO
 *   "mutex" and "atomic" print the correct total on every run.
 *
 * THINGS TO FIGURE OUT
 *   - Which __sync function adds to a variable atomically? It wants a
 *     POINTER to the variable.
 *   - Does the atomic version need a mutex at all?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_atomic_counter.c -o ex2
 *   time ./ex2 race
 *   time ./ex2 mutex
 *   time ./ex2 atomic
 *
 * QUESTIONS
 *   1. Rank the three by speed. Why is the atomic version faster than
 *      the mutex?
 *   2. If you needed to update an x AND a y together (like the lecture's
 *      point example), could you use two atomic operations? Why not?
 */

#include <stdio.h>
#include <string.h>
#include <pthread.h>

#define ITERATIONS 10000000

long counter = 0;
pthread_mutex_t mutex;

void *race_increment( void *arg ) {
    (void) arg;
    for ( int i = 0; i < ITERATIONS; i++ ) {
        counter++;
    }
    return NULL;
}

void *mutex_increment( void *arg ) {
    (void) arg;
    for (int i = 0; i < ITERATIONS; i++) {
        pthread_mutex_lock( &mutex );
        counter++;
        pthread_mutex_unlock( &mutex );
    }
    return NULL;
}

void *atomic_increment( void *arg ) {
    (void) arg;
    for ( int i = 0; i < ITERATIONS; i++ ) {
        __sync_add_and_fetch( &counter, 1 );
    }
    return NULL;
}

int main( int argc, char **argv ) {
    void *(*fn)( void * ) = NULL;
    if ( argc == 2 && strcmp( argv[1], "race" ) == 0 )   fn = race_increment;
    if ( argc == 2 && strcmp( argv[1], "mutex" ) == 0 )  fn = mutex_increment;
    if ( argc == 2 && strcmp( argv[1], "atomic" ) == 0 ) fn = atomic_increment;
    if ( fn == NULL ) {
        printf( "Usage: %s race|mutex|atomic\n", argv[0] );
        return 1;
    }

    pthread_mutex_init(&mutex, NULL);

    pthread_t a, b;
    pthread_create( &a, NULL, fn, NULL );
    pthread_create( &b, NULL, fn, NULL );
    pthread_join( a, NULL );
    pthread_join( b, NULL );
    printf( "expected %d, got %ld\n", 2 * ITERATIONS, counter );

    pthread_mutex_destroy(&mutex);
    return 0;
}
