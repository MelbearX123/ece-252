# Lecture 18 — Deadlock Avoidance

Slides: [slides.pdf](slides.pdf)

Prevention (Lecture 17) tried to make deadlock impossible by removing one of the first three conditions. In practice it only made deadlock **less likely**. So we have to live with deadlock being **possible**. But possible isn't the same as inevitable. **Avoidance** steers around it, and the basic strategy is: **never allow a cycle in the resource allocation graph.**

Limiting the dining philosophers to four at the table was already avoidance. Four philosophers can't make enough requests to complete a cycle. That works there, but it doesn't generalize.

## 1. Ordering of Resources

Give every resource a number, and **always request resources in increasing order**.

| Thread P | Thread Q |
|----------|----------|
| `wait( a )` | `wait( b )` ← requests in the opposite order |
| `wait( b )` | `wait( a )` |

If both threads request `a` first and then `b` (or both request `b` then `a`), the deadlock can't happen.

**Formally:** assign each resource R*i* a unique integer f(R*i*).
- A process holding R*i* may request R*j* only if **f(R*j*) > f(R*i*)**. That's strictly greater, so if you need several of the same resource, ask for them all in one request.
- To get R*i* while already holding some R*j* with f(R*j*) > f(R*i*), you must first release every R*k* with f(R*k*) ≥ f(R*i*).

**Dining philosophers:** number the chopsticks 0–4.
- Philosopher 0 takes 0 then 1. Philosopher 1 takes 1 then 2. And so on.
- The **last** philosopher would take 4 then 0, but that's descending, so she must take **0 then 4** instead.
- She blocks on 0, which leaves 4 free for her neighbour. No deadlock.

**Proof by contradiction:**
1. Suppose there's a circular wait: P*i* waits for R*i*, which is held by P*i*+1, and P*n* waits for R*n*, which is held by P0.
2. P*i*+1 holds R*i* while requesting R*i*+1, so f(R*i*) < f(R*i*+1) for every *i*.
3. Chaining these gives f(R0) < f(R1) < … < f(R*n*) < f(R0).
4. That says f(R0) < f(R0), which is impossible.

**In practice** ordering is enforced by **coding convention and code review**, for example "always lock mutexes in alphabetical order". This gets tricky when two pointers point to the same mutex. Which name counts?

## 2. Safe and Unsafe States

Another approach: each process declares in advance the **maximum** of each resource type it might ever need. The OS uses that to decide when to make a process wait.

- A state is **safe** if there's **some** order to run the processes so that **every** one finishes, even if they all immediately ask for their maximum.
- That order is a **safe sequence** ⟨P1, P2, …, P*n*⟩. Each P*i*'s remaining needs can be met by what's free now **plus** what P1…P*i*−1 will release when they finish.
- **Safe → no deadlock.**
- **Unsafe → deadlock is possible, not certain.** The analysis is worst-case, and processes may never actually ask for their maximum.

### Example: one resource type, 10 instances

| Process | Has | Max | Still needs |
|---------|-----|-----|-------------|
| A | 3 | 9 | 6 |
| B | 2 | 4 | 2 |
| C | 2 | 7 | 5 |

That's 3 free. Is it **safe**? Yes:
1. Run **B**: it needs 2 and 3 are free. It finishes and releases 4, so 5 are free.
2. Run **C**: it needs 5 and 5 are free. It finishes, so 7 are free.
3. Run **A**: it needs 6 and 7 are free. It finishes.

Now suppose **A asks for one more and gets it**: A has 4 and 2 are free.
1. A needs 5, which is more than 2, so it can't finish. C needs 5, also more than 2.
2. **B** needs 2 and 2 are free. It runs and finishes, so 4 are free.
3. Now A needs 5 and C needs 5, but only 4 are free. Stuck. The state is **unsafe**.

So granting A's request moved the system from safe to unsafe.

## 3. Resource-Allocation-Graph Algorithm

This works when every resource has **one instance** and every process declares its needs up front.

- Add a **claim edge** P*i* ⇢ R*j* (dashed): "P*i* may request R*j* someday."
- When P*i* actually requests R*j*, the claim edge becomes a **request** edge.
- When the request is granted, it becomes an **assignment** edge.
- When P*i* releases R*j*, it goes back to being a claim edge.
- **Grant a request only if turning it into an assignment edge doesn't create a cycle.** Use any cycle-detection algorithm from data structures. A cycle means the state would be unsafe, so deny the request.

## 4. The Banker's Algorithm

This generalizes to **multiple instances** of each resource type. It's named after a small-town banker who lends out more cash than he has on hand, betting that not everyone will withdraw at once, but never lends so much that he couldn't satisfy everyone in *some* order.

It works on two matrices and three vectors:

| Name | Meaning |
|------|---------|
| **Assigned** (matrix) | Row *i* = how many of each resource P*i* holds now |
| **Still needed** (matrix) | Row *i* = Max − Assigned for P*i* |
| **E** | Existing: total instances of each resource |
| **P** | Possessed: sum of the Assigned matrix |
| **A** | Available: E − P |

**Is the state safe?** (Tanenbaum)
1. Find a row *r* whose **still-needed ≤ A** for every resource. If there isn't one, the state is **unsafe**.
2. Pretend P*r* gets what it needs and finishes. Mark it done and add its **assigned** resources back into A.
3. Repeat until either everyone is done (**safe**), or nobody left can be satisfied (**unsafe**).

If several rows qualify in step 1, it doesn't matter which you pick. A only grows, so you can't make things worse.

**Granting a request:** do a **what-if**. Pretend the request is granted, then run the safety check. If the result would be unsafe, deny the request or make the process wait.

**In practice the banker's algorithm is basically useless:**
- Processes rarely know their maximum needs in advance.
- The number of processes keeps changing.
- Resources can suddenly vanish (unplugged device, network down, broken printer).

---

## New Functions Introduced

None. This lecture is about strategies, not new APIs.

## Exercises

1. [ex1_lock_ordering.c](ex1_lock_ordering.c): fix a deadlocking bank transfer by always locking accounts in the same order.
2. [ex2_bankers.md](ex2_bankers.md): decide whether states are safe, by hand, with the banker's algorithm.
