/*
 * Lecture 20 — Exercise 2: Escape from Hoth
 *
 * GOAL
 *   Pair up fighter units with transports using the scoreboard pattern,
 *   so that exactly one group launches at a time.
 *
 * WHAT'S PROVIDED
 *   GROUPS fighter threads (each one is a PAIR of X-Wings) and GROUPS
 *   transport threads, arriving in a jumbled order. launch() records
 *   what happens. The harness counts how often two transports were on
 *   the launch pad at once (that's a bug), and checks that every thread
 *   launched.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   - A fighter unit never launches until a transport is ready for it,
 *     and vice versa.
 *   - "transports on the pad at once" is always 0.
 *   - Everyone launches: fighters launched == transports launched == GROUPS.
 *
 * THINGS TO FIGURE OUT
 *   - Each side checks the scoreboard: is someone from the OTHER side
 *     already waiting? If so, call them forward. If not, add yourself to
 *     the count and get in line.
 *   - What protects the scoreboard counters?
 *   - The next group must not start until the transport has finished
 *     launching. In the lecture, which thread unlocks the mutex, and
 *     when? (One branch intentionally does NOT unlock it.)
 *   - Never wait on a queue while holding the mutex.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g -pthread ex2_hoth.c -o ex2
 *   ./ex2
 *
 * QUESTIONS
 *   1. Run it with no synchronization first. What goes wrong?
 *   2. Why don't the fighters post the mutex when they find a transport
 *      already waiting? Who does, and why is that enough?
 *   3. What happens if there are more fighter units than transports?
 */

#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#define GROUPS 10

/* ---- harness bookkeeping (already thread-safe; don't change) ---- */
pthread_mutex_t pad_lock = PTHREAD_MUTEX_INITIALIZER;
int transports_on_pad = 0, collisions = 0;
int fighters_launched = 0, transports_launched = 0;

void launch( int is_transport, int id ) {
    printf( "%s %d launching\n", is_transport ? "transport" : "fighters ", id );
    pthread_mutex_lock( &pad_lock );
    if ( is_transport ) {
        if ( ++transports_on_pad > 1 ) collisions++;
        transports_launched++;
    } else {
        fighters_launched++;
    }
    pthread_mutex_unlock( &pad_lock );

    usleep( is_transport ? 5000 : 1000 );   /* transports are slow */

    if ( is_transport ) {
        pthread_mutex_lock( &pad_lock );
        transports_on_pad--;
        pthread_mutex_unlock( &pad_lock );
    }
}
/* ----------------------------------------------------------------- */

int fighters = 0;
int transports = 0;
sem_t fighter_queue;
sem_t transport_queue;
sem_t mutex;

void *fighter( void *arg ) {
    int id = *(int *) arg;
    sem_wait(&mutex);
    if (transports > 0) {
        transports--;
        sem_post(&transport_queue);
    } else {
        fighters++;
        sem_post(&mutex);
        sem_wait(&fighter_queue);
    }
    launch( 0, id );
    return NULL;
}

void *transport( void *arg ) {
    int id = *(int *) arg;
    sem_wait(&mutex);
    if (fighters > 0) {
        fighters--;
        sem_post(&fighter_queue);
    } else {
        transports++;
        sem_post(&mutex);
        sem_wait(&transport_queue);
    }
    launch( 1, id );
    sem_post(&mutex);
    return NULL;
}

int main( void ) {
    pthread_t f[GROUPS], t[GROUPS];
    int ids[GROUPS];

    /* TODO */
    sem_init(&fighter_queue, 0, 0);
    sem_init(&transport_queue, 0, 0);
    sem_init(&mutex, 0, 1);

    for ( int i = 0; i < GROUPS; i++ ) {
        ids[i] = i;
    }
    /* arrive in a jumbled order: some fighters first, then some transports... */
    for ( int i = 0; i < GROUPS; i++ ) {
        if ( i % 3 == 0 ) {
            pthread_create( &t[i], NULL, transport, &ids[i] );
            pthread_create( &f[i], NULL, fighter, &ids[i] );
        } else {
            pthread_create( &f[i], NULL, fighter, &ids[i] );
            usleep( 500 );
            pthread_create( &t[i], NULL, transport, &ids[i] );
        }
    }
    for ( int i = 0; i < GROUPS; i++ ) {
        pthread_join( f[i], NULL );
        pthread_join( t[i], NULL );
    }

    printf( "fighters launched: %d, transports launched: %d (should both be %d)\n",
            fighters_launched, transports_launched, GROUPS );
    printf( "transports on the pad at once: %d\n", collisions );

    sem_destroy(&fighter_queue);
    sem_destroy(&transport_queue);
    sem_destroy(&mutex);
    return 0;
}
