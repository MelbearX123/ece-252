# Lecture 17 — Deadlock

Slides: [slides.pdf](slides.pdf)

The third classical problem, the **dining philosophers**, leads into a proper look at **deadlock**: what it is, the four conditions that cause it, how to draw it as a graph, and the first way of dealing with it, **prevention**.

## 1. The Dining Philosophers

Dijkstra, 1965. Five philosophers sit at a round table with a bowl of rice in the middle and **five single chopsticks**, one between each pair of neighbours. A philosopher spends most of the time thinking. To eat, she picks up the chopstick on her **left** and the one on her **right**, one at a time. Philosophers are polite and never grab a chopstick out of someone's hand. After eating, she puts both down and goes back to thinking.

It's a silly scenario, but it's a memorable stand-in for a whole class of problems.

**Naive solution:** each chopstick is a binary semaphore. Pick up left, then right, eat, put both down.
- **Problem:** if all five sit down at once, each picks up her left chopstick. No right chopstick is free, so nobody can eat. That's **deadlock**.
- A philosopher who *never* gets both chopsticks **starves**, which is where the name comes from.

**Better ideas:**

| Idea | Works? | Downside |
|------|--------|----------|
| Protect the whole table with one binary semaphore | Yes, no deadlock and no starvation | Only **one** philosopher eats at a time, out of five seats |
| Allow at most **4** at the table (a general semaphore starting at 4) | Yes. **Pigeonhole principle**: 4 people and 5 chopsticks means at least one can get two | |
| Some pick up **left first**, others **right first** | Yes, no deadlock | |

## 2. What Deadlock Is

> "The **permanent** blocking of a set of processes that either compete for system resources or communicate with each other." (Stallings)

- **Permanent** is the key word. Everyone blocked on a disk read is temporary, because the read will finish.
- It's deadlock when each process in the set is blocked waiting for an event that **only another blocked process in the set** can cause.

**Traffic example:** four cars arrive at a four-way stop at the same moment. Each needs two quadrants of the intersection. If all four drivers go at once, each holds one quadrant and waits for the next, and nobody moves.

Deadlock doesn't need symmetric threads. It can happen **only sometimes**:

| Thread P | Thread Q |
|----------|----------|
| `wait( a )` | `wait( b )` |
| `wait( b )` | `wait( a )` |
| [critical section] | [critical section] |
| `post( a )` | `post( b )` |
| `post( b )` | `post( a )` |

If P gets `a`, then there's a switch and Q gets `b`, each is stuck waiting for what the other holds. Side by side it's obvious. In real code it usually isn't.

## 3. Reusable vs. Consumable Resources

| Kind | Meaning | Examples |
|------|---------|----------|
| **Reusable** | One process at a time; not used up. Lock it, use it, release it. | CPU, memory, files, semaphores |
| **Consumable** | Created, then destroyed when consumed | Interrupts, keypresses, posts, messages |

The P/Q example above deadlocks over **reusable** resources. Deadlock is rarer with consumable ones, but possible. For example, if every process does a blocking receive, nobody ever sends.

## 4. The Four Conditions for Deadlock

1. **Mutual exclusion:** a resource belongs to at most one process at a time.
2. **Hold-and-wait:** a process holding resources can request more, and may have to wait for them.
3. **No preemption:** a resource can't be taken away from its holder. Only the holder can release it.
4. **Circular wait:** there's a **cycle** in the resource allocation graph.

If 1–3 are true, deadlock is **possible**. It actually **happens** only when 4 is also true. Like a disaster that needs a chain of failures, **break any link and deadlock can't happen**.

## 5. Resource Allocation Graphs

A directed graph of the current state of the system:

| Drawn as | Means |
|----------|-------|
| Circle **Pn** | A process |
| Box **Rn** with dots | A resource; each dot is one instance (a binary semaphore has 1 dot) |
| Edge **Pi → Rj** | **Request**: Pi is waiting for Rj |
| Edge **Rj → Pi** | **Assignment**: Pi holds an instance of Rj |

- A request edge turns into an assignment edge as soon as it's granted. Releasing the resource deletes the edge.
- **No cycle** means definitely no deadlock.
- **A cycle** means there **may** be deadlock:
  - If every resource has **one instance**, a cycle **is** deadlock.
  - With multiple instances, a cycle might not be deadlock. If a process outside the cycle (like P2 or P4 in the slides) releases an instance, the cycle can break.

## 6. Dealing with Deadlock

Four approaches:
1. **Ignore it** (this lecture)
2. **Prevention** (this lecture)
3. **Avoidance** (Lecture 18)
4. **Detection** (Lecture 19)

### Option 1: Ignore it

Pretend it can't happen, or that it's someone else's fault. Windows does this: the user sees "not responding" and kills the process in Task Manager. The OS can blame the program authors, but **we are the program authors**, so we can't.

### Option 2: Prevention

Make deadlock **impossible** by knocking out one of the first three conditions.

**Mutual exclusion: usually can't remove it.** It's there to prevent corrupted state and crashes, and removing it is a cure worse than the disease. In *your own* program, though, you may be able to avoid needing a lock at all. For example, give each thread its own copy of the data, or use an algorithm that doesn't need locking. Locks are something we use because we must, not because we like them.

**Hold-and-wait: hard to remove in general.**
- Requesting everything up front isn't realistic. Opening a document doesn't ask whether you'll print it later.
- Releasing everything before asking for more isn't realistic either, because memory can't easily be given back.
- Releasing only *some* resources makes deadlock less likely, not impossible.

**Two-phase locking** works in your own code. Try to lock everything you need. If you don't get it **all**, release what you got and try again. You never **wait while holding** anything. A philosopher who gets one chopstick but not the other puts it back down.

This doesn't work with a plain `sem_wait`, because once you're blocked, you can't release anything. You need a lock call that **returns instead of blocking**, which is what the **trylock** functions do:

```c
int pthread_mutex_trylock( pthread_mutex_t *mutex );
int pthread_rwlock_tryrdlock( pthread_rwlock_t *rwlock );
int pthread_rwlock_trywrlock( pthread_rwlock_t *rwlock );
int sem_trywait( sem_t *sem );   /* -1 with errno = EAGAIN if it would have blocked */
```

**Always check the return value.** `0` is the only way to know you got the lock, because the code carries on either way.

Dining philosophers with two-phase locking:

```c
int locked_both = 0;
while ( locked_both == 0 ) {
    int locked1 = pthread_mutex_trylock( chopstick1 );
    int locked2 = pthread_mutex_trylock( chopstick2 );
    if ( locked1 != 0 && locked2 == 0 ) {
        pthread_mutex_unlock( chopstick2 );     /* got only #2: put it back */
    } else if ( locked1 == 0 && locked2 != 0 ) {
        pthread_mutex_unlock( chopstick1 );     /* got only #1: put it back */
    } else if ( locked1 != 0 && locked2 != 0 ) {
        /* got neither: do nothing, try again */
    } else {
        locked_both = 1;
    }
}
eat( );
pthread_mutex_unlock( chopstick1 );
pthread_mutex_unlock( chopstick2 );
```

**No preemption: only the OS can remove it.** If P1 holds R1 and R2, is blocked waiting for R3, and P2 asks for R1 and R2, the OS **takes** them from P1. P1 then waits for all three. This only works for resources whose state can be **saved and restored**, like the CPU's registers. You can't preempt a printer halfway through a printout. So again it makes deadlock less likely, not impossible, and it isn't something you can implement in your own program.

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `pthread_mutex_trylock` | `<pthread.h>` | `int pthread_mutex_trylock( pthread_mutex_t *m )` | Lock if free; otherwise return non-zero **immediately** (`EBUSY`). 0 means you got it. |
| `pthread_rwlock_tryrdlock` | `<pthread.h>` | `int pthread_rwlock_tryrdlock( pthread_rwlock_t *rw )` | Non-blocking read lock. |
| `pthread_rwlock_trywrlock` | `<pthread.h>` | `int pthread_rwlock_trywrlock( pthread_rwlock_t *rw )` | Non-blocking write lock. |
| `sem_trywait` | `<semaphore.h>` | `int sem_trywait( sem_t *sem )` | Non-blocking wait. Returns -1 with `errno == EAGAIN` if it would block. |

## Exercises

1. [ex1_philosophers.c](ex1_philosophers.c): watch the dining philosophers deadlock, then fix it with two-phase locking.
2. [ex2_deadlock_conditions.md](ex2_deadlock_conditions.md): spot the four conditions and read resource allocation graphs.
