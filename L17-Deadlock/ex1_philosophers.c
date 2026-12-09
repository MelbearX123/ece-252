/*
 * Lecture 17 — Exercise 1: Dining Philosophers
 *
 * GOAL
 *   See the naive dining philosophers deadlock, then prevent it with
 *   two-phase locking (trylock), breaking the hold-and-wait condition.
 *
 * WHAT'S PROVIDED
 *   NUM_PHILOSOPHERS threads. Chopstick i is a pthread mutex that sits
 *   between philosopher i and philosopher i+1. Each philosopher eats
 *   MEALS times. pick_up() is the naive version from the lecture: grab
 *   the left chopstick, then the right one.
 *
 * STEPS
 *   1. Run it as-is. It should freeze before everyone has eaten. (Press
 *      Ctrl-C to stop it.) Explain what state every thread is stuck in.
 *   2. Rewrite pick_up() so a philosopher never WAITS while holding a
 *      chopstick: try to get both, and if you only got one, put it back
 *      and try again. Only change pick_up().
 *   3. Run it several times. Everyone should finish every time.
 *
 * THINGS TO FIGURE OUT
 *   - What does trylock return when it succeeds? When it fails?
 *   - There are four cases (got both, got only left, got only right,
 *     got neither). What do you do in each?
 *   - Which of the four deadlock conditions did you break?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_philosophers.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. Your fix has a loop that keeps retrying. Is a philosopher who is
 *      retrying blocked, or using CPU?
 *   2. Could all five keep picking up and putting down chopsticks in
 *      lockstep forever without anyone eating? (Lecture 19 names this.)
 *   3. Name the other ways from the lecture you could have fixed this.
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define NUM_PHILOSOPHERS 5
#define MEALS 5

pthread_mutex_t chopstick[NUM_PHILOSOPHERS];

void pick_up( int left, int right ) {
    int locked_both = 0;
    while (locked_both == 0) {
        int locked1 = pthread_mutex_trylock(&chopstick[left]);
        usleep( 1000 );       
        int locked2 = pthread_mutex_trylock(&chopstick[right]);

        if (locked1 != 0 && locked2 == 0) {
            pthread_mutex_unlock(&chopstick[right]);
        } else if (locked1 == 0 && locked2 != 0) {
            pthread_mutex_unlock(&chopstick[left]);
        } else {
            locked_both = 1;
        }
    }
}

void put_down( int left, int right ) {
    pthread_mutex_unlock( &chopstick[left] );
    pthread_mutex_unlock( &chopstick[right] );
}

void *philosopher( void *arg ) {
    int id = *(int *) arg;
    int left = id;
    int right = ( id + 1 ) % NUM_PHILOSOPHERS;

    for ( int meal = 1; meal <= MEALS; meal++ ) {
        usleep( 1000 );                     /* think */
        pick_up( left, right );
        printf( "philosopher %d eats meal %d\n", id, meal );
        usleep( 1000 );                     /* eat */
        put_down( left, right );
    }
    printf( "philosopher %d is full\n", id );
    return NULL;
}

int main( void ) {
    pthread_t threads[NUM_PHILOSOPHERS];
    int ids[NUM_PHILOSOPHERS];

    for ( int i = 0; i < NUM_PHILOSOPHERS; i++ ) {
        pthread_mutex_init( &chopstick[i], NULL );
    }
    for ( int i = 0; i < NUM_PHILOSOPHERS; i++ ) {
        ids[i] = i;
        pthread_create( &threads[i], NULL, philosopher, &ids[i] );
    }
    for ( int i = 0; i < NUM_PHILOSOPHERS; i++ ) {
        pthread_join( threads[i], NULL );
    }
    for ( int i = 0; i < NUM_PHILOSOPHERS; i++ ) {
        pthread_mutex_destroy( &chopstick[i] );
    }
    printf( "everyone ate!\n" );
    return 0;
}
