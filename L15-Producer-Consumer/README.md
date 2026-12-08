# Lecture 15 — The Producer-Consumer Problem

Slides: [slides.pdf](slides.pdf)

OS textbooks have a few **classical synchronization problems**: real-world-sounding scenarios that stand in for problems an OS really faces. Any new synchronization scheme gets tested against them. We'll look at three: **producer-consumer** (this lecture), **readers-writers** (Lecture 16) and the **dining philosophers** (Lecture 17).

## 1. The Problem

Also called the **bounded-buffer problem**. Two threads share a buffer of fixed size `BUFFER_SIZE`:

- The **producer** generates data and puts it into the buffer.
- The **consumer** takes data out of the buffer.

Rules:
- You **can't write into a full buffer**. The producer must wait for space.
- You **can't read from an empty buffer**. The consumer must wait for an item.

This generalizes to *p* producers and *c* consumers. We start with one of each.

## 2. Attempt 1: One Mutex and Busy-Waiting

Keep a shared `count` of items, protected by `mutex`:

| Producer | Consumer |
|----------|----------|
| [produce item] | `removed = false` |
| `added = false` | `while removed is false` |
| `while added is false` | &nbsp;&nbsp;`wait( mutex )` |
| &nbsp;&nbsp;`wait( mutex )` | &nbsp;&nbsp;`if count > 0` |
| &nbsp;&nbsp;`if count < BUFFER_SIZE` | &nbsp;&nbsp;&nbsp;&nbsp;[remove item]; `count--`; `removed = true` |
| &nbsp;&nbsp;&nbsp;&nbsp;[add item]; `count++`; `added = true` | &nbsp;&nbsp;`post( mutex )` |
| &nbsp;&nbsp;`post( mutex )` | [consume item] |

This works, but a thread waiting for space or for an item **spins** and wastes CPU.

## 3. Attempt 2: Two Counting Semaphores

This version blocks instead of spinning. It uses two general semaphores:

| Semaphore | Starts at | Means |
|-----------|-----------|-------|
| `items` | **0** | how many slots are **full** |
| `spaces` | **`BUFFER_SIZE`** | how many slots are **empty** |

| Producer | Consumer |
|----------|----------|
| [produce item] | `wait( items )` |
| `wait( spaces )` | [remove item from buffer] |
| [add item to buffer] | `post( spaces )` |
| `post( items )` | [consume item] |

- When the buffer is full, `spaces` is 0, so the producer blocks.
- When the buffer is empty, `items` is 0, so the consumer blocks.

This only works with **exactly one producer and one consumer**. Two producers could both write into the **same** "next" slot.

## 4. Attempt 3: Multiple Producers and Consumers

Add a binary semaphore `mutex` (starts at 1) around the actual buffer access:

| Producer | Consumer |
|----------|----------|
| [produce item] | `wait( items )` |
| `wait( spaces )` | `wait( mutex )` |
| `wait( mutex )` | [remove item from buffer] |
| [add item to buffer] | `post( mutex )` |
| `post( mutex )` | `post( spaces )` |
| `post( items )` | [consume item] |

**A wait inside another wait** is a warning sign for deadlock. It doesn't guarantee deadlock, but you have to analyze the code. Try to build a scenario where everyone is stuck. If you can't, the solution is probably fine. This one is correct.

### The wrong order deadlocks

Swap the waits so `mutex` is taken **first**:

| Producer | Consumer |
|----------|----------|
| `wait( mutex )` | `wait( mutex )` |
| `wait( spaces )` | `wait( items )` |
| ... | ... |

Suppose the buffer is empty and the consumer runs first:
1. The consumer gets `mutex`.
2. It then **blocks on `items`** while still holding `mutex`.
3. The producer blocks on `mutex` and can never add an item.

That's **deadlock**. It won't happen every run; it'll probably work most of the time. But one deadlock scenario is enough to reject a solution.

**Rule of thumb:** wait on the counting semaphore first, then take the mutex. Never block on something while holding the mutex.

## 5. Single Producer/Consumer in C

```c
#define BUFFER_SIZE 20
sem_t spaces;
sem_t items;
int counter = 0;
int *buffer;

void *producer( void *arg ) {
    int pindex = 0;
    while ( counter < 10000 ) {
        int v = produce();
        sem_wait( &spaces );
        buffer[pindex] = v;
        pindex = (pindex + 1) % BUFFER_SIZE;    /* circular buffer */
        sem_post( &items );
    }
    pthread_exit( NULL );
}

void *consumer( void *arg ) {
    int cindex = 0;
    int ctotal = 0;
    while ( ctotal < 10000 ) {
        sem_wait( &items );
        int temp = buffer[cindex];
        buffer[cindex] = -1;
        cindex = (cindex + 1) % BUFFER_SIZE;
        sem_post( &spaces );
        consume( temp );          /* consume OUTSIDE the synchronized part */
        ++ctotal;
    }
    pthread_exit( NULL );
}

/* in main: */
sem_init( &spaces, 0, BUFFER_SIZE );
sem_init( &items, 0, 0 );
```

Each side keeps its **own index** into the buffer and wraps around with `%`. That's a **circular buffer**.

## 6. The pthread Mutex

You *can* use a semaphore as a mutex, but pthreads has a dedicated type for it, `pthread_mutex_t`. It's either locked or unlocked, and that's all you need to know.

```c
pthread_mutex_init( pthread_mutex_t *mutex, pthread_mutexattr_t *attributes );  /* attrs: NULL is fine */
pthread_mutex_lock( pthread_mutex_t *mutex );       /* blocks if locked */
pthread_mutex_trylock( pthread_mutex_t *mutex );    /* never blocks; returns 0 if you got it */
pthread_mutex_unlock( pthread_mutex_t *mutex );
pthread_mutex_destroy( pthread_mutex_t *mutex );

pthread_mutex_t mymutex = PTHREAD_MUTEX_INITIALIZER;   /* static initialization shortcut */
```

- A new mutex starts **unlocked**.
- It's an error to unlock a mutex that isn't locked, **or one that another thread locked**. A mutex has an **owner**; a semaphore doesn't. That's why signalling (Lecture 14) needs a semaphore.
- `trylock` comes back in Lecture 17.
- Destroying a **locked** mutex is **undefined behaviour**. It might work on some systems or some of the time, then break suddenly later. Reading an uninitialized variable is UB too.

## 7. Ten Producers, Ten Consumers

Now the indices are **shared globals**, so a mutex protects them:

```c
int buffer[BUFFER_SIZE];
int pindex = 0;
int cindex = 0;
sem_t spaces;
sem_t items;
pthread_mutex_t mutex;

void *producer( void *arg ) {
    int *id = (int *) arg;
    for ( int i = 0; i < 10000; ++i ) {
        int num = produce( *id );
        sem_wait( &spaces );
        pthread_mutex_lock( &mutex );
        buffer[pindex] = num;
        pindex = (pindex + 1) % BUFFER_SIZE;
        pthread_mutex_unlock( &mutex );
        sem_post( &items );
    }
    free( arg );
    pthread_exit( NULL );
}

void *consumer( void *arg ) {
    int *id = (int *) arg;
    for ( int i = 0; i < 10000; ++i ) {
        sem_wait( &items );
        pthread_mutex_lock( &mutex );
        int num = buffer[cindex];
        buffer[cindex] = -1;
        cindex = (cindex + 1) % BUFFER_SIZE;
        pthread_mutex_unlock( &mutex );
        sem_post( &spaces );
        consume( *id, num );
    }
    free( id );
    pthread_exit( NULL );
}
```

`main` mallocs a separate `int` id for each thread, so each one gets its own copy (Lecture 10). It inits both semaphores and the mutex, creates and joins 20 threads, then destroys everything.

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `pthread_mutex_init` | `<pthread.h>` | `int pthread_mutex_init( pthread_mutex_t *m, const pthread_mutexattr_t *attr )` | Create a mutex (unlocked). `attr` can be `NULL`. |
| `pthread_mutex_lock` | `<pthread.h>` | `int pthread_mutex_lock( pthread_mutex_t *m )` | Lock; **block** if someone else holds it. |
| `pthread_mutex_trylock` | `<pthread.h>` | `int pthread_mutex_trylock( pthread_mutex_t *m )` | Try to lock **without blocking**. Returns 0 if you got it. |
| `pthread_mutex_unlock` | `<pthread.h>` | `int pthread_mutex_unlock( pthread_mutex_t *m )` | Unlock. Only the thread that locked it may unlock it. |
| `pthread_mutex_destroy` | `<pthread.h>` | `int pthread_mutex_destroy( pthread_mutex_t *m )` | Clean up an **unlocked** mutex. |
| `PTHREAD_MUTEX_INITIALIZER` | `<pthread.h>` | `pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;` | Static initialization instead of calling init. |

## Exercises

1. [ex1_bounded_buffer.c](ex1_bounded_buffer.c): one producer, one consumer, a tiny buffer, and two semaphores.
2. [ex2_many_producers.c](ex2_many_producers.c): several producers and consumers sharing one buffer, adding a mutex.
