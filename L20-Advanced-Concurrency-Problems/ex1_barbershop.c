/*
 * Lecture 20 — Exercise 1: The Barbershop
 *
 * GOAL
 *   Implement the lecture's barbershop: a barber, a waiting room with
 *   CHAIRS chairs, and customers who leave if the shop is full.
 *
 * WHAT'S PROVIDED
 *   - NUM_CUSTOMERS customer threads arrive at random-ish times.
 *   - One barber thread that loops forever; main cancels it at the end.
 *   - get_hair_cut(), turned_away() and cut_hair() record what happens.
 *     The harness counts haircuts and customers turned away.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - Every customer either gets a haircut or is turned away:
 *       haircuts + turned away == NUM_CUSTOMERS
 *   - Some customers ARE turned away (the barber is slow).
 *   - The program always finishes.
 *
 * THINGS TO FIGURE OUT
 *   - How does a customer know the shop is full? (What is "full" in
 *     terms of the number of customers inside?)
 *   - A customer who leaves must not leave anything locked behind.
 *   - How does the barber sleep until there's a customer, and how does
 *     he call the next customer forward?
 *   - When should a customer call turned_away()?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex1_barbershop.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   1. Set CHAIRS to 100. Does anyone get turned away now?
 *   2. Why is turning customers away better than letting them all wait?
 *   3. Why can main safely cancel the barber while he's waiting?
 *   4. Look closely at the lecture's solution. Once the barber has called
 *      a customer forward, is there anything stopping him from calling
 *      the NEXT customer before the first one's get_hair_cut() is done?
 *      What extra semaphores would guarantee only one customer at a time?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define CHAIRS 3
#define NUM_CUSTOMERS 20

/* ---- harness bookkeeping (already thread-safe; don't change) ---- */
pthread_mutex_t stats_lock = PTHREAD_MUTEX_INITIALIZER;
int haircuts = 0, turned = 0;

void get_hair_cut( int id ) {
    printf( "customer %2d: getting a haircut\n", id );
    usleep( 20000 );
    pthread_mutex_lock( &stats_lock );
    haircuts++;
    pthread_mutex_unlock( &stats_lock );
}

void turned_away( int id ) {
    printf( "customer %2d: shop is full, leaving\n", id );
    pthread_mutex_lock( &stats_lock );
    turned++;
    pthread_mutex_unlock( &stats_lock );
}

void cut_hair( void ) {
    usleep( 20000 );
}
/* ----------------------------------------------------------------- */

int customers = 0;
sem_t mutex;
sem_t barber_s;
sem_t customer_s;

void *customer( void *arg ) {
    int id = *(int *) arg;
    sem_wait(&mutex);
    if (customers == CHAIRS + 1) {
        sem_post(&mutex);
        turned_away(id);
        return NULL;
    }
    customers++;
    sem_post(&mutex);
    sem_post(&customer_s);
    get_hair_cut(id);
    sem_wait(&mutex);
    customers--;
    sem_post(&mutex);
    return NULL;
}

void *barber( void *arg ) {
    (void) arg;
    while ( 1 ) {
        sem_wait(&customer_s);
        sem_post(&barber_s);
        cut_hair();
    }
}

int main( void ) {
    pthread_t b, c[NUM_CUSTOMERS];
    int ids[NUM_CUSTOMERS];

    sem_init(&mutex, 0, 1);
    sem_init(&barber_s, 0, 0);
    sem_init(&customer_s, 0, 0);

    pthread_create( &b, NULL, barber, NULL );
    for ( int i = 0; i < NUM_CUSTOMERS; i++ ) {
        ids[i] = i;
        pthread_create( &c[i], NULL, customer, &ids[i] );
        usleep( 5000 );                     /* customers arrive faster than the barber cuts */
    }
    for ( int i = 0; i < NUM_CUSTOMERS; i++ ) {
        pthread_join( c[i], NULL );
    }
    pthread_cancel( b );
    pthread_join( b, NULL );

    printf( "haircuts: %d, turned away: %d, total: %d (should be %d)\n",
            haircuts, turned, haircuts + turned, NUM_CUSTOMERS );

    sem_destroy(&mutex);
    sem_destroy(&barber_s);
    sem_destroy(&customer_s);
    return 0;
}
