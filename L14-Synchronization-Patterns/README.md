# Lecture 14 — Synchronization Patterns

Slides: [slides.pdf](slides.pdf)

Lecture 13 used semaphores for two jobs: mutual exclusion (the linked list) and serialization (Alice waits for Bob). These are two of several **synchronization patterns**: standard ways to coordinate threads that come up again and again. This lecture works through them in pseudocode. "Statement A1" just means "some line of code in thread A"; what it does doesn't matter. The examples come from *The Little Book of Semaphores* (Downey).

## 1. Signalling

This is Alice and Bob from Lecture 13. One thread tells another that something has happened. `sem` starts at **0**.

| Thread A | Thread B |
|----------|----------|
| 1. Statement A1 | 1. `wait( sem )` |
| 2. `post( sem )` | 2. Statement B2 |

- If B gets to `wait` first, it blocks until A posts.
- If A posts first, `sem` becomes 1 and B's `wait` goes straight through.
- Either way, **A1 happens before B2**.

Note that the thread that posts is **not** the thread that waits. That's fine for a semaphore. It's something a mutex (Lecture 15) is *not* meant for.

## 2. Rendezvous

Signalling in **both directions**: two threads must both reach a point before either continues.

| Thread A | Thread B |
|----------|----------|
| Statement A1 | Statement B1 |
| Statement A2 | Statement B2 |

We want **A1 before B2** *and* **B1 before A2**. That needs two semaphores, `aArrived` and `bArrived`, both starting at **0**.

**Attempt 1: wait, then post. This deadlocks.**

| Thread A | Thread B |
|----------|----------|
| A1 | B1 |
| `wait( bArrived )` | `wait( aArrived )` |
| `post( aArrived )` | `post( bArrived )` |
| A2 | B2 |

Each thread waits for the other's post, and neither ever reaches its post. This is **deadlock**: every thread is permanently stuck, and nothing outside (like a disk interrupt) will ever unstick them. Lectures 17–19 cover deadlock in depth.

**Attempt 2: post, then wait. This works, and it's the best solution.**

| Thread A | Thread B |
|----------|----------|
| A1 | B1 |
| `post( aArrived )` | `post( bArrived )` |
| `wait( bArrived )` | `wait( aArrived )` |
| A2 | B2 |

Whoever arrives first posts and then waits. Whoever arrives last posts, which unblocks the first, and then goes straight through its own wait.

**Variation: one posts first, the other waits first.** This also avoids deadlock, but it's less efficient. It can force an extra switch between threads, because the second thread to arrive may still have to wait.

## 3. Mutual Exclusion

```
wait( mutex )
critical section
post( mutex )
```

`mutex` starts at **1**. If it started at 0, nobody could ever get in, which is deadlock.

Every thread runs the **same** code, so this is a **symmetric** solution. Symmetric solutions are easier to reason about and **scale**: any number of threads can use the same pattern. In an **asymmetric** solution, different threads run different code (like signalling).

## 4. Multiplex

This is the same code as mutual exclusion, but the semaphore starts at **n**, so **at most n threads** are in the critical section at once.

- **Restaurant:** there are only so many seats. When they're full, new customers wait for someone to leave.
- **Database:** too many concurrent queries slow everything down until they time out. One-at-a-time is too strict, but 5 at once is fine. So start the semaphore at 5.

## 5. Barrier

A rendezvous for **n threads**: nobody continues past the barrier until all n have arrived. Use a shared `count`, protected by `mutex` (starts at 1), and a `barrier` semaphore (starts at 0) where threads wait.

**Attempt 1: the last thread posts once.** Only **one** waiting thread gets released. The rest wait forever for posts that never come.

**Attempt 2: the last thread posts n times.** This works, but it can cost **2n** process switches. The last thread to arrive is probably low priority, so each thread it wakes runs immediately, and then the system has to come back to it.

**Attempt 3: the turnstile.** Each thread lets the next one through:

```
wait( mutex )
count++
post( mutex )
if count == n
    post( barrier )
end if
wait( barrier )     ┐ turnstile: a wait followed
post( barrier )     ┘ immediately by a post
```

A **turnstile** lets one thread through at a time, like a subway gate, and it can be locked to stop everyone. It starts locked (0). The nth thread unlocks it, and each thread that passes lets the next one through. That's only **n** switches.

**Reading `count` outside the mutex** on the `if` line is technically a race. Here, the alternative is worse. Moving the whole thing inside the mutex looks like this:

```
wait( mutex )
count++
if count == n
    post( barrier )
end if
wait( barrier )
post( barrier )
post( mutex )        ← never reached by the first thread
```

This **deadlocks**. The first thread blocks on `barrier` while **holding `mutex`**, so nobody else can increment `count`. This is a very common way to cause deadlock: **blocking on a semaphore while inside a critical section.**

## 6. The Reusable Barrier

The barrier above only works **once**, because `count` never goes back down. Programs usually loop, so we want a barrier that resets itself.

**Attempt 1:** after the critical point, decrement `count`, and when it hits 0, lock the turnstile again (`wait( turnstile )`).
- **Problem:** reading `count` outside the mutex now matters. Threads n−1 and n can **both** see `count == n` and **both** post, which leaves the turnstile unlocked with an extra post.

**Attempt 2:** move the `count` checks inside the mutex. Posting while holding the mutex is fine, because posting never blocks.
- **Problem:** a fast thread can loop around and get through the first part again while slower threads are still leaving. It ends up a "lap" ahead.

**Attempt 3: the two-phase barrier.** Use two turnstiles. Everyone waits at turnstile 1 until the last thread arrives. Then everyone waits at turnstile 2 until the last thread leaves. `turnstile1` starts at **0** (locked) and `turnstile2` starts at **1** (open).

```
 1. wait( mutex )
 2. count++
 3. if count == n
 4.     wait( turnstile2 )      lock the second
 5.     post( turnstile1 )      unlock the first
 6. end if
 7. post( mutex )
 8. wait( turnstile1 )
 9. post( turnstile1 )
10. [critical point]
11. wait( mutex )
12. count--
13. if count == 0
14.     wait( turnstile1 )      lock the first
15.     post( turnstile2 )      unlock the second
16. end if
17. post( mutex )
18. wait( turnstile2 )
19. post( turnstile2 )
```

It's called a **two-phase barrier** because every thread waits twice. A thread can't start the next lap until every thread has passed turnstile 2.

---

## Pattern Summary

| Pattern | Semaphore(s) and initial value | Guarantees |
|---------|-------------------------------|------------|
| Signalling | `sem = 0` | A1 happens before B2 |
| Rendezvous | `aArrived = 0`, `bArrived = 0` | Both threads arrive before either continues |
| Mutual exclusion | `mutex = 1` | At most 1 thread in the critical section |
| Multiplex | `mutex = n` | At most n threads in the critical section |
| Barrier | `mutex = 1`, `barrier = 0`, plus `count` | All n threads arrive before any continues |
| Reusable barrier | `mutex = 1`, `turnstile1 = 0`, `turnstile2 = 1`, plus `count` | Barrier that works in a loop |

## New Functions Introduced

None. This lecture uses `sem_init`, `sem_wait`, `sem_post` and `sem_destroy` from Lecture 13.

## Exercises

1. [ex1_rendezvous.c](ex1_rendezvous.c): make two threads meet up before either continues.
2. [ex2_barrier.c](ex2_barrier.c): make N threads wait at a barrier until all have arrived.
