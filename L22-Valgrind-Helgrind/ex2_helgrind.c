/*
 * Lecture 22 — Exercise 2: Helgrind
 *
 * GOAL
 *   Learn to read Helgrind's output by using it to find the concurrency
 *   bugs in this program.
 *
 * WHAT'S PROVIDED
 *   Two threads move "stock" between two warehouses, each protected by
 *   its own mutex, and both also bump a shared counter of how many moves
 *   happened. It has TWO concurrency bugs:
 *     - a data race, and
 *     - a lock-ordering problem (a deadlock waiting to happen).
 *   The second thread starts a little later, so in practice the threads
 *   barely overlap and the program finishes fine. That's the point:
 *   Helgrind can spot problems that didn't actually bite this time.
 *
 * STEPS
 *   1. Compile with -g -pthread and run it normally a few times.
 *   2. Run it under Helgrind (with --read-var-info=yes). Find:
 *        - the "Possible data race" report: which variable, which lines?
 *        - the "lock order" report: which two locks, which two lines?
 *   3. Fix both, then run Helgrind again until it reports 0 errors.
 *
 * THINGS TO FIGURE OUT
 *   - For the race: is the fix a lock you already have, or a new one?
 *     (Or something from Lecture 21?)
 *   - For the lock order: Helgrind calls the first order it saw the
 *     "correct" one. Does it matter which one you change?
 *
 * COMPILE / RUN
 *   sudo apt install valgrind         (once, if you don't have it)
 *   gcc -Wall -g -pthread ex2_helgrind.c -o ex2
 *   valgrind --tool=helgrind --read-var-info=yes ./ex2
 *
 * QUESTIONS
 *   1. The program never deadlocked when you ran it. Why did Helgrind
 *      still complain about lock order?
 *   2. Why doesn't Helgrind complain about the threads both READING
 *      MOVES?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define MOVES 50

int stock_a = 1000;
int stock_b = 1000;
pthread_mutex_t lock_a = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t lock_b = PTHREAD_MUTEX_INITIALIZER;

int moves_done = 0;

void *a_to_b( void *arg ) {
    (void) arg;
    for ( int i = 0; i < MOVES; i++ ) {
        pthread_mutex_lock( &lock_a );
        pthread_mutex_lock( &lock_b );
        stock_a--;
        stock_b++;
        moves_done++;
        pthread_mutex_unlock( &lock_b );
        pthread_mutex_unlock( &lock_a );
        usleep( 100 );
    }
    return NULL;
}

void *b_to_a( void *arg ) {
    (void) arg;
    usleep( 500000 );           /* start a bit later than a_to_b */
    for ( int i = 0; i < MOVES; i++ ) {
        pthread_mutex_lock( &lock_a ); //FIX, move lock order
        pthread_mutex_lock( &lock_b );
        stock_b--;
        stock_a++;
        moves_done++;                   //FIX, move inside lock
        pthread_mutex_unlock( &lock_b );
        pthread_mutex_unlock( &lock_a );
        usleep( 100 );
    }
    return NULL;
}

int main( void ) {
    pthread_t t1, t2;
    pthread_create( &t1, NULL, a_to_b, NULL );
    pthread_create( &t2, NULL, b_to_a, NULL );
    pthread_join( t1, NULL );
    pthread_join( t2, NULL );
    printf( "a = %d, b = %d, moves = %d (should be %d)\n",
            stock_a, stock_b, moves_done, 2 * MOVES );
    return 0;
}
