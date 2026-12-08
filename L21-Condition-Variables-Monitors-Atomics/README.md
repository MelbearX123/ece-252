# Lecture 21 — Condition Variables, Monitors, Atomic Types

Slides: [slides.pdf](slides.pdf)

Three more synchronization tools:
- **Condition variables**: wait for the *data* to reach some state, instead of guarding a region of code.
- **Monitors**: package data and its synchronization together so it's harder to get wrong.
- **Atomic operations**: hardware-backed operations that need no lock at all.

## 1. Condition Variables

A semaphore guards a **critical region** ("at most n threads in here"). A condition variable lets threads wait for **a condition on the data**, like "count has reached 12", without polling (lock, check, unlock, repeat).

Think of it as an **event**, like a hardware interrupt instead of polling. When the event happens you can wake up:
- **one** waiting thread (**signal**), or
- **all** waiting threads (**broadcast**). This is what makes it more than the signalling pattern from Lecture 14.

```c
pthread_cond_init( pthread_cond_t *cv, pthread_condattr_t *attributes );   /* NULL attrs are fine */
pthread_cond_wait( pthread_cond_t *cv, pthread_mutex_t *mutex );
pthread_cond_signal( pthread_cond_t *cv );
pthread_cond_broadcast( pthread_cond_t *cv );
pthread_cond_destroy( pthread_cond_t *cv );
```

**A condition variable is always used with a mutex.**
- Call `pthread_cond_wait` **only while holding the mutex**.
- While waiting, it **releases the mutex automatically**.
- When woken, it **re-locks the mutex** before returning.
- You unlock the mutex yourself when you're done.

### Example (from the pthreads tutorial)

```c
int count = 0;
pthread_mutex_t count_mutex;
pthread_cond_t count_threshold_cv;

void *inc_count( void *arg ) {
    for ( int i = 0; i < 10; i++ ) {
        pthread_mutex_lock( &count_mutex );
        count++;
        if ( count == COUNT_LIMIT ) {
            printf( "Condition Fulfilled!\n" );
            pthread_cond_signal( &count_threshold_cv );
            printf( "Sent signal.\n" );
        }
        pthread_mutex_unlock( &count_mutex );
    }
    pthread_exit( NULL );
}

void *watch_count( void *arg ) {
    pthread_mutex_lock( &count_mutex );
    while ( count < COUNT_LIMIT ) {             /* a WHILE, not an if: re-check after waking */
        pthread_cond_wait( &count_threshold_cv, &count_mutex );
        printf( "Watcher has woken up.\n" );
    }
    pthread_mutex_unlock( &count_mutex );
    pthread_exit( NULL );
}
```

### The lost wakeup problem

If you signal and **nobody is waiting yet, the signal is lost**. Condition variables don't remember signals the way semaphores do. Signalling before anyone waits is almost always a logic error. Sometimes, though, nobody cares about a broadcast, and that's fine.

This is why `watch_count` checks `count < COUNT_LIMIT` **before** waiting. If the counters already hit the limit before the watcher started, it doesn't wait for a signal that already went by.

### A barrier with broadcast

The Lecture 14 barrier has the last thread post once, and then each thread posts the next one through the turnstile. That's a lot of calls. Broadcast does it in one.

| Semaphore barrier | Condition-variable barrier |
|---|---|
| `wait( mutex )` | `wait( mutex )` |
| `count++` | `count++` |
| `if count == n` → `post( barrier )` | `if count < n` → `cond_wait( barrier, mutex )` |
| `post( mutex )` | `else` → `cond_broadcast( barrier )` |
| `wait( barrier )` | `post( mutex )` |
| `post( barrier )` | |

It looks odd to wait **before** unlocking the mutex, but `cond_wait` releases the mutex while it waits. The last thread doesn't wait at all; it broadcasts.

> **Errata in the slides:** the C version writes `while ( count < NUM_THREADS ) { … } else { … }`. `while … else` isn't valid C. One correct version:
> ```c
> void barrier( ) {
>     pthread_mutex_lock( &lock );
>     count++;
>     if ( count == NUM_THREADS ) {
>         pthread_cond_broadcast( &cv );
>     } else {
>         while ( count < NUM_THREADS ) {
>             pthread_cond_wait( &cv, &lock );
>         }
>     }
>     pthread_mutex_unlock( &lock );
> }
> ```

Signalling *n* times in a loop would work too, but then why use a condition variable instead of a semaphore?

## 2. Monitors

A **monitor** packages up **shared data together with the operations on it**, with the synchronization built in, so programmers don't write locking code by hand. It's the same idea as a class in object-oriented programming.

Why bother? Manual locking is easy to get wrong:

```c
void foo( ) {
    pthread_mutex_lock( &l );
    /* Read some data */
    if ( condition ) {
        printf( "Cannot continue due to reasons...\n" );
        return;                          /* oops: returns with l still locked! */
    }
    /* More stuff */
    pthread_mutex_unlock( &l );
}
```

In a function that's hundreds of lines long, that early return is easy to miss.

**Java's `synchronized`** is a monitor. Only one thread at a time can be in a synchronized method of a given object. The others wait in the lock's **entry set**.

```java
public synchronized void doSomething() {
    // Synchronized area
}

public void exampleMethod() {
    synchronized( object ) {    // lock acquired on entry
        // Critical section
    }                           // lock released automatically, even on return or exception
}
```

Monitors show up mostly in object-oriented languages, where encapsulation (private fields) can **force** all access to go through the monitor.

## 3. Atomic Types

This pattern is correct but has a lot of overhead if it runs often:

```c
pthread_mutex_lock( lock );
shared_var++;
pthread_mutex_unlock( lock );
```

**GCC provides atomic built-ins.** Where possible they compile to single uninterruptible hardware instructions, like test-and-set from Lecture 12. Otherwise GCC falls back to a locking implementation.

- `type` must be an integer or pointer type of 1, 2, 4 or 8 bytes (for example `int`).
- These are **GCC-specific**. C11 added atomic types to the language itself, and the kernel's `atomic_t` is for kernel use only.

```c
type __sync_lock_test_and_set( type *ptr, type value );   /* store value, return the OLD value */

bool __sync_bool_compare_and_swap( type *ptr, type oldval, type newval );  /* if *ptr == oldval, set newval */
type __sync_val_compare_and_swap( type *ptr, type oldval, type newval );

/* do the operation, return the OLD value */
type __sync_fetch_and_add( type *ptr, type value );
type __sync_fetch_and_sub( type *ptr, type value );
type __sync_fetch_and_or( type *ptr, type value );
type __sync_fetch_and_and( type *ptr, type value );
type __sync_fetch_and_xor( type *ptr, type value );
type __sync_fetch_and_nand( type *ptr, type value );

/* do the operation, return the NEW value */
type __sync_add_and_fetch( type *ptr, type value );
type __sync_sub_and_fetch( type *ptr, type value );
/* ...and or/and/xor/nand versions */
```

`__sync_lock_test_and_set` has an unfortunate name. It isn't the test-and-set instruction from Lecture 12; it's an atomic **swap**: it stores the new value and returns the old one.

**Reading:** x86 has no atomic read instruction, because an ordinary read of 32-bit-aligned data is already atomic there. Relying on that is x86-specific and might give you a stale value. To be sure, do an atomic add of 0. For full portability, use C11 or a mutex.

**Atomics aren't enough for multi-field updates:**

```c
struct point { volatile int x; volatile int y; };

__sync_lock_test_and_set( &p1->x, 25 );
__sync_lock_test_and_set( &p1->y, 30 );
```

Each store is atomic, but the **pair** isn't:
- A reader could see (25, 0).
- Another writer storing (10, 15) in between could leave (10, 30).

**If several writes must happen as one package, use a mutex.**

## 4. Spinlocks

Common in the Linux kernel. Instead of blocking, a thread **keeps checking** in a loop until the lock is free. It's an integer: 0 means free (set it to 1 and go in), nonzero means keep checking.

```c
spin_lock( &lock );
/* Critical Section */
spin_unlock( &lock );
```

Busy-waiting is normally wasteful. It's worth it only when the expected wait is **shorter than the cost of blocking, switching to another thread, and unblocking again**.

**Reader-writer spinlocks** use a 24-bit reader counter plus an unlock flag:

| Counter | Flag | Meaning |
|---------|------|---------|
| 0 | 1 | Released and available |
| 0 | 0 | Held for writing |
| n > 0 | 0 | Held for reading by n threads |
| n > 0 | 1 | Invalid |

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `pthread_cond_init` | `<pthread.h>` | `int pthread_cond_init( pthread_cond_t *cv, const pthread_condattr_t *attr )` | Create a condition variable. `attr` can be `NULL`. |
| `pthread_cond_wait` | `<pthread.h>` | `int pthread_cond_wait( pthread_cond_t *cv, pthread_mutex_t *m )` | **Holding `m`**: release it, sleep until signalled, then re-lock `m`. |
| `pthread_cond_signal` | `<pthread.h>` | `int pthread_cond_signal( pthread_cond_t *cv )` | Wake **one** waiting thread (lost if nobody is waiting). |
| `pthread_cond_broadcast` | `<pthread.h>` | `int pthread_cond_broadcast( pthread_cond_t *cv )` | Wake **all** waiting threads. |
| `pthread_cond_destroy` | `<pthread.h>` | `int pthread_cond_destroy( pthread_cond_t *cv )` | Clean up. |
| `PTHREAD_COND_INITIALIZER` | `<pthread.h>` | `pthread_cond_t cv = PTHREAD_COND_INITIALIZER;` | Static initialization. |
| `__sync_fetch_and_add` (and family) | built into GCC | `type __sync_fetch_and_add( type *ptr, type value )` | Atomically add; return the **old** value. |
| `__sync_add_and_fetch` (and family) | built into GCC | `type __sync_add_and_fetch( type *ptr, type value )` | Atomically add; return the **new** value. |
| `__sync_lock_test_and_set` | built into GCC | `type __sync_lock_test_and_set( type *ptr, type value )` | Atomically store `value`; return the old value. |
| `__sync_bool_compare_and_swap` | built into GCC | `bool __sync_bool_compare_and_swap( type *ptr, type oldval, type newval )` | If `*ptr == oldval`, set it to `newval`. Returns whether it did. |

## Exercises

1. [ex1_cond_barrier.c](ex1_cond_barrier.c): build a barrier with a condition variable and a broadcast.
2. [ex2_atomic_counter.c](ex2_atomic_counter.c): fix Lecture 10's racing counter with a GCC atomic, and time it against a mutex.
