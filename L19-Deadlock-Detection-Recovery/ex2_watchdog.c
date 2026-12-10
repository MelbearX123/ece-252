/*
 * Lecture 19 — Exercise 2: Watchdog Timer
 *
 * GOAL
 *   Implement the lecture's "assumption algorithm": if a job takes too
 *   long, assume it is deadlocked and take recovery action.
 *
 * WHAT'S PROVIDED
 *   Two threads, P and Q, each lock two mutexes and do some work.
 *     ./ex2         Q locks them in the opposite order to P (can deadlock)
 *     ./ex2 safe    Q locks them in the same order as P (never deadlocks)
 *   main starts P and Q and waits for them.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Start a watchdog alongside P and Q.
 *   - If P and Q both finish first: stop the watchdog and print
 *       job finished, watchdog cancelled
 *     then exit normally.
 *   - If TIMEOUT seconds pass first: print
 *       watchdog: no progress after 3 s, assuming deadlock
 *     and recover by ending the whole program with a failure status
 *     (that's the "mass murder" strategy).
 *
 * THINGS TO FIGURE OUT
 *   - The watchdog can be its own thread. What does it do?
 *   - How does main stop the watchdog once the job is done? Will that
 *     work while the watchdog is in the middle of sleeping?
 *   - Which function ends the WHOLE process, not just one thread?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_watchdog.c -o ex2
 *   ./ex2 safe
 *   ./ex2
 *   echo $?          (check the exit status after each)
 *
 * QUESTIONS
 *   1. Set WORK_USEC to 4000000 (4 s of "work") and run ./ex2 safe.
 *      What does the watchdog report? Is it right? What did the lecture
 *      call this?
 *   2. Is killing everything a good recovery here? What would "murder"
 *      look like instead, and what makes it harder?
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#define TIMEOUT 3
#define WORK_USEC 100000

pthread_mutex_t a = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t b = PTHREAD_MUTEX_INITIALIZER;
int safe_order = 0;

void *thread_p( void *arg ) {
    (void) arg;
    pthread_mutex_lock( &a );
    usleep( 1000 );
    pthread_mutex_lock( &b );
    printf( "P: working\n" );
    usleep( WORK_USEC );
    pthread_mutex_unlock( &b );
    pthread_mutex_unlock( &a );
    return NULL;
}

void *thread_q( void *arg ) {
    (void) arg;
    pthread_mutex_t *first = safe_order ? &a : &b;
    pthread_mutex_t *second = safe_order ? &b : &a;
    pthread_mutex_lock( first );
    usleep( 1000 );
    pthread_mutex_lock( second );
    printf( "Q: working\n" );
    usleep( WORK_USEC );
    pthread_mutex_unlock( second );
    pthread_mutex_unlock( first );
    return NULL;
}

void *watchdog( void *arg ) {
    (void) arg;
    sleep(TIMEOUT);
    printf("watchdog: no progress after %d s, assuming deadlock\n", TIMEOUT);
    exit(EXIT_FAILURE);
}

int main( int argc, char **argv ) {
    if ( argc > 1 && strcmp( argv[1], "safe" ) == 0 ) {
        safe_order = 1;
    }

    pthread_t p, q, wd;
    pthread_create(&wd, NULL, watchdog, NULL);
    pthread_create( &p, NULL, thread_p, NULL );
    pthread_create( &q, NULL, thread_q, NULL );
    pthread_join( p, NULL );
    pthread_join( q, NULL );

    pthread_cancel(wd);
    pthread_join(wd, NULL);
    printf("job finished, watchdog cancelled\n");
    return 0;
}
