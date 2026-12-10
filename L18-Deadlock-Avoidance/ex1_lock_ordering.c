/*
 * Lecture 18 — Exercise 1: Lock Ordering
 *
 * GOAL
 *   Avoid deadlock by imposing an ORDER on lock acquisition, so a cycle
 *   in the resource allocation graph can never form.
 *
 * WHAT'S PROVIDED
 *   Two bank accounts, each with its own mutex. transfer( from, to, amt )
 *   locks the "from" account, then the "to" account, moves the money, and
 *   unlocks both. One thread keeps moving money from account 0 to account
 *   1, and another keeps moving money from 1 to 0, at the same time.
 *
 * STEPS
 *   1. Run it as-is. It should freeze. (Press Ctrl-C to stop it.)
 *      Explain why using the P / Q example from the lecture.
 *   2. Fix transfer() so it can never deadlock, by making every thread
 *      lock the two accounts in the SAME order no matter which direction
 *      the money is going. Use the account's id as its number.
 *      Only change transfer().
 *   3. Run it several times: it should finish every time, and the total
 *      money should still be 2000.
 *
 * THINGS TO FIGURE OUT
 *   - Which account should be locked first? Which one second?
 *   - The money still has to move in the right direction. Only the
 *     LOCKING order changes.
 *   - Does the unlock order matter for deadlock?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_lock_ordering.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. Which of the four deadlock conditions does lock ordering break?
 *   2. The lecture says ordering is usually enforced by "convention and
 *      code review". What could go wrong in a big program?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>

#define TRANSFERS 1000

typedef struct {
    int id;
    int balance;
    pthread_mutex_t lock;
} account_t;

account_t accounts[2];

void transfer( account_t *from, account_t *to, int amount ) {
    if (from->id < to->id) {
        pthread_mutex_lock( &from->lock );
        usleep( 100 );                    
        pthread_mutex_lock( &to->lock );
    } else {
        pthread_mutex_lock( &to->lock );
        usleep( 100 );                    
        pthread_mutex_lock( &from->lock );
    }

    from->balance -= amount;
    to->balance += amount;


    if (from->id < to->id) {
        pthread_mutex_unlock( &to->lock );
        pthread_mutex_unlock( &from->lock );
    } else {
        pthread_mutex_unlock( &from->lock );
        pthread_mutex_unlock( &to->lock );
    }
}

void *zero_to_one( void *arg ) {
    (void) arg;
    for ( int i = 0; i < TRANSFERS; i++ ) {
        transfer( &accounts[0], &accounts[1], 1 );
    }
    return NULL;
}

void *one_to_zero( void *arg ) {
    (void) arg;
    for ( int i = 0; i < TRANSFERS; i++ ) {
        transfer( &accounts[1], &accounts[0], 1 );
    }
    return NULL;
}

int main( void ) {
    for ( int i = 0; i < 2; i++ ) {
        accounts[i].id = i;
        accounts[i].balance = 1000;
        pthread_mutex_init( &accounts[i].lock, NULL );
    }

    pthread_t a, b;
    pthread_create( &a, NULL, zero_to_one, NULL );
    pthread_create( &b, NULL, one_to_zero, NULL );
    pthread_join( a, NULL );
    pthread_join( b, NULL );

    printf( "account 0: %d, account 1: %d, total: %d\n",
            accounts[0].balance, accounts[1].balance,
            accounts[0].balance + accounts[1].balance );

    for ( int i = 0; i < 2; i++ ) {
        pthread_mutex_destroy( &accounts[i].lock );
    }
    return 0;
}
