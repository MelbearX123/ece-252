# Lecture 16 — The Readers-Writers Problem

Slides: [slides.pdf](slides.pdf)

The second classical problem. Many threads share some data. **Readers** only look at it; **writers** change it. Unlike producer-consumer, **some concurrency is allowed**:

1. **Any number of readers** may be in the critical section at once.
2. **Only one writer** may be in the critical section, and while it's there, **no readers** either.

This is how file systems usually behave. Anyone can read a file at the same time, but only one thread writes, and nobody reads half-written data. Plain mutual exclusion would also be *correct*, but letting readers run in parallel is a big performance win.

## 1. First Solution: The Light Switch

Shared state:
- `readers`: how many readers are in the room
- `mutex` (starts at 1): protects `readers`
- `roomEmpty` (starts at 1): a writer needs the room empty

| Writer | Reader |
|--------|--------|
| `wait( roomEmpty )` | `wait( mutex )` |
| [write data] | `readers++` |
| `post( roomEmpty )` | `if readers == 1` → `wait( roomEmpty )` |
| | `post( mutex )` |
| | [read data] |
| | `wait( mutex )` |
| | `readers--` |
| | `if readers == 0` → `post( roomEmpty )` |
| | `post( mutex )` |

- The **first reader in** locks the room against writers. Later readers just walk in.
- The **last reader out** unlocks it.
- It's called the **light switch**: the first one in turns the lights on, and the last one out turns them off.

**Deadlock?** There's a wait on `roomEmpty` inside the `mutex` critical section, so you have to check. A reader only blocks there if a **writer** is inside. The writer finishes in finite time and posts, so there's no deadlock.

**Starvation? Yes.** Suppose readers are inside and a writer arrives and waits. More readers keep arriving before the last one leaves. Each reader is only inside briefly, but the room is **never empty**, so the writer waits forever.

This is **starvation**: a thread never gets to run. It isn't deadlock, because the readers keep making progress. But it breaks requirement 3 from Lecture 13 (no indefinite delay), so the solution is rejected even if starvation is unlikely.

## 2. No Starvation: Add a Turnstile

When a writer arrives, readers already inside can finish, but **no new readers may start**. Add a binary semaphore `turnstile` (starts at 1):

| Writer | Reader |
|--------|--------|
| `wait( turnstile )` | `wait( turnstile )` |
| `wait( roomEmpty )` | `post( turnstile )` |
| [write data] | *...the light switch from before...* |
| `post( turnstile )` | |
| `post( roomEmpty )` | |

- The writer **locks the turnstile**, so new readers queue up there, and then waits for the room to drain.
- Readers pass straight through the turnstile (wait then post) unless a writer is holding it.
- **No deadlock:** if the writer is blocked on `roomEmpty`, there are readers inside, and they will leave.
- **No priority for writers:** when the writer posts the turnstile, it might let in a reader or a writer. A crowd of readers may get in before the next writer.

## 3. Writer Priority

Split `roomEmpty` into `noReaders` and `noWriters`. Readers hold `noWriters`; a writer holds both. Writers can now starve readers, which we accept here.

| Writer | Reader |
|--------|--------|
| `wait( writeMutex )` | `wait( noReaders )` |
| `writers++` | `wait( readMutex )` |
| `if writers == 1` → `wait( noReaders )` | `readers++` |
| `post( writeMutex )` | `if readers == 1` → `wait( noWriters )` |
| `wait( noWriters )` | `post( readMutex )` |
| [write data] | `post( noReaders )` |
| `post( noWriters )` | [read data] |
| `wait( writeMutex )` | `wait( readMutex )` |
| `writers--` | `readers--` |
| `if writers == 0` → `post( noReaders )` | `if readers == 0` → `post( noWriters )` |
| `post( writeMutex )` | `post( readMutex )` |

The writer is now a mirror image of the reader. The first writer to arrive locks out new readers, and the last writer to leave lets them back in.

## 4. The pthread Readers-Writers Lock

This is a lot of code to get right, so pthreads gives you a ready-made **rwlock**, `pthread_rwlock_t`:

```c
pthread_rwlock_init( pthread_rwlock_t *rwlock, pthread_rwlockattr_t *attr );
pthread_rwlock_rdlock( pthread_rwlock_t *rwlock );      /* lock for reading */
pthread_rwlock_tryrdlock( pthread_rwlock_t *rwlock );
pthread_rwlock_wrlock( pthread_rwlock_t *rwlock );      /* lock for writing */
pthread_rwlock_trywrlock( pthread_rwlock_t *rwlock );
pthread_rwlock_unlock( pthread_rwlock_t *rwlock );      /* releases whichever kind you hold */
pthread_rwlock_destroy( pthread_rwlock_t *rwlock );
```

- Lock and trylock are split into **read** and **write** versions.
- There's only one **unlock**. The library knows which kind you hold, just like `close()` knows what kind of file descriptor it's closing.
- One thread may read-lock *n* times, but then it must unlock *n* times.
- Whether readers or writers get priority is **implementation-defined**. Where possible, writers win over readers of equal priority, but your system may vary.

### Before and after

```c
/* The old way: light switch by hand */
int readers;
pthread_mutex_t mutex;
sem_t roomEmpty;

void *writer( void *arg ) {
    sem_wait( &roomEmpty );
    write_data( arg );
    sem_post( &roomEmpty );
}

void *reader( void *read ) {
    pthread_mutex_lock( &mutex );
    readers++;
    if ( readers == 1 ) {
        sem_wait( &roomEmpty );
    }
    pthread_mutex_unlock( &mutex );
    read_data( read );
    pthread_mutex_lock( &mutex );
    readers--;
    if ( readers == 0 ) {
        sem_post( &roomEmpty );
    }
    pthread_mutex_unlock( &mutex );
}
```

```c
/* With a rwlock */
pthread_rwlock_t rwlock;

void *writer( void *arg ) {
    pthread_rwlock_wrlock( &rwlock );
    write_data( arg );
    pthread_rwlock_unlock( &rwlock );
}

void *reader( void *read ) {
    pthread_rwlock_rdlock( &rwlock );
    read_data( read );
    pthread_rwlock_unlock( &rwlock );
}
```

## 5. Search-Insert-Delete

This extends the problem to **three** kinds of thread working on a shared linked list:

| Thread | Rule | Most like |
|--------|------|-----------|
| **Searcher** | Any number at once | Reader |
| **Inserter** | One insert at a time, but it can run alongside searches | A reader, plus its own mutex |
| **Deleter** | One at a time, and **no** searchers or inserters | Writer |

The solution uses two light switches, `no_searchers` and `no_inserters`, plus a `perform_insert` mutex:

```c
void *searcher_thread( void *target ) {
    pthread_mutex_lock( &searcher_mutex );
    searchers++;
    if ( searchers == 1 ) sem_wait( &no_searchers );
    pthread_mutex_unlock( &searcher_mutex );
    search( target );
    pthread_mutex_lock( &searcher_mutex );
    searchers--;
    if ( searchers == 0 ) sem_post( &no_searchers );
    pthread_mutex_unlock( &searcher_mutex );
}

void *deleter_thread( void *to_delete ) {
    sem_wait( &no_searchers );
    sem_wait( &no_inserters );
    delete( to_delete );
    sem_post( &no_inserters );
    sem_post( &no_searchers );
}

void *inserter_thread( void *to_insert ) {
    /* light switch on no_inserters (same shape as the searcher) ... */
    node *insert_after = find_insert_location( );
    pthread_mutex_lock( &perform_insert );       /* one insert at a time */
    insert( to_insert, insert_after );
    pthread_mutex_unlock( &perform_insert );
    /* ... light switch off */
}
```

**Lecture question:** could you do this with a `pthread_rwlock_t`, even though there are three kinds of thread?

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `pthread_rwlock_init` | `<pthread.h>` | `int pthread_rwlock_init( pthread_rwlock_t *rw, const pthread_rwlockattr_t *attr )` | Create a readers-writers lock. `attr` can be `NULL`. |
| `pthread_rwlock_rdlock` | `<pthread.h>` | `int pthread_rwlock_rdlock( pthread_rwlock_t *rw )` | Lock for **reading**. Many readers can hold it at once. |
| `pthread_rwlock_tryrdlock` | `<pthread.h>` | `int pthread_rwlock_tryrdlock( pthread_rwlock_t *rw )` | Non-blocking read lock. Returns 0 on success. |
| `pthread_rwlock_wrlock` | `<pthread.h>` | `int pthread_rwlock_wrlock( pthread_rwlock_t *rw )` | Lock for **writing** (exclusive). |
| `pthread_rwlock_trywrlock` | `<pthread.h>` | `int pthread_rwlock_trywrlock( pthread_rwlock_t *rw )` | Non-blocking write lock. Returns 0 on success. |
| `pthread_rwlock_unlock` | `<pthread.h>` | `int pthread_rwlock_unlock( pthread_rwlock_t *rw )` | Release whichever lock (read or write) you hold. |
| `pthread_rwlock_destroy` | `<pthread.h>` | `int pthread_rwlock_destroy( pthread_rwlock_t *rw )` | Clean up the lock. |

## Exercises

1. [ex1_light_switch.c](ex1_light_switch.c): protect a shared record with the light-switch solution (a mutex and a semaphore).
2. [ex2_rwlock.c](ex2_rwlock.c): solve the same problem with a `pthread_rwlock_t`.
