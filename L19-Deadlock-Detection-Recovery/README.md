# Lecture 19 — Deadlock Detection & Recovery

Slides: [slides.pdf](slides.pdf)

Prevention and avoidance both come with big drawbacks. Avoidance is also **conservative**: it refuses a request if there's even a small chance of deadlock. The last option is to **let every request go ahead, check later whether there's a deadlock, and fix it if there is.**

The OS is in the best position to detect deadlock, but commercial OSes don't. You can do it inside your own program, but you won't have the full picture, because you can't see inside other processes or the kernel. Most programs don't bother. **Database servers** are the classic program that does.

## 1. The Wait-For Graph

When every resource has **one instance**, simplify the resource allocation graph into a **wait-for graph**. Remove the resource boxes and draw **Pi → Pj** directly, meaning "Pi is waiting for something Pj holds".

- There's an edge Pi → Pj **if and only if** the resource allocation graph has a request Pi → Rk **and** an assignment Rk → Pj.
- **A cycle in the wait-for graph means there IS a deadlock** (and only then).
- Cycle detection is Θ(n²). The idea: from each node, follow every path. If you get back to the start, there's a cycle.

## 2. General Detection Algorithm (Multiple Instances)

From Tanenbaum. There are *n* processes and *m* resource types.

| Name | Meaning |
|------|---------|
| **E** = [E1 … Em] | **Existing:** total instances of each resource |
| **A** = [A1 … Am] | **Available:** instances not assigned to anyone |
| **C** (n × m) | **Current allocation:** C*ij* = how many of resource *j* P*i* holds |
| **R** (n × m) | **Requests:** R*ij* = how many of resource *j* P*i* is waiting for |

Every instance is either allocated or available, so for every resource *j*: **Σ*i* C*ij* + A*j* = E*j*.**

Vector comparison: **X ≤ Y** means X*i* ≤ Y*i* for **every** *i*.

**Algorithm.** Start with every process unmarked.
1. Find an **unmarked** P*i* whose request row fits what's available: **R*i* ≤ A**.
2. If one is found, it can finish. Add back what it holds, **A = A + C*i***, mark it, and go to step 1.
3. If none is found, stop. **Any unmarked processes are deadlocked.**

This assumes the worst case: processes keep everything until they finish. It runs in Θ(m × n²). It's very similar to the banker's algorithm, but it uses **current requests** instead of declared maximums.

### Worked example

```
E = [4, 2, 3, 1]        A = [2, 1, 0, 0]

     C (has)               R (wants)
P1 [ 0 0 1 0 ]         P1 [ 2 0 0 1 ]
P2 [ 2 0 0 1 ]         P2 [ 1 0 1 0 ]
P3 [ 0 1 2 0 ]         P3 [ 2 1 0 0 ]
```

1. P1 needs resource 4, but none is available. P2 needs resource 3, and none is available. **P3** fits: [2,1,0,0] ≤ [2,1,0,0]. Mark it. **A = [2,2,2,0]**.
2. P1 still can't get resource 4. **P2** now fits. Mark it. **A = [4,2,2,1]**.
3. **P1** fits. Mark it. **A = [4,2,3,1]**.
4. Everyone is marked, so **no deadlock**. Sanity check: the final A equals E.

## 3. The Assumption Algorithm

Simpler: if something's taking **too long**, *assume* it's deadlocked and act. You might be wrong (it may just be slow), but user patience is limited, and you don't have full information anyway.

The usual way to implement it is a **watchdog timer**:
- Start a timer when you begin something that might deadlock.
- If the task finishes first, **cancel the timer**.
- If the **timer fires first**, assume deadlock and start recovery.

## 4. When to Run Detection

Detection is expensive: Θ(n²) for the wait-for graph, Θ(m·n²) for the general algorithm. Options:
- On **every** resource request. Probably too often.
- Only when a request **can't be granted** (someone blocks).
- **Periodically.**
- When **CPU usage is low**. That avoids slowing a busy system, and a drop in CPU usage can itself be a *sign* of deadlock, because stuck processes don't use the CPU.

Check more often if deadlock is **frequent** or its consequences are **severe**.

## 5. Recovery Strategies

You can always notify a human operator, but here are the automatic options. None of them are pleasant: you can lose data, delay programs, and so on. A system can use several.

| Strategy | Really means | Notes |
|----------|--------------|-------|
| **Robbery** | **Preemption** | Take a resource from a victim and give it to someone else until the cycle breaks, then give it back. Only for resources whose state can be **saved and restored** (CPU, network), not a printer or memory. |
| **Mass murder** | Kill **every** deadlocked process | Surprisingly common, and the cycle is definitely broken. No victim to choose. But if the same timing happens again on restart, it deadlocks again. |
| **Murder** | Kill **one** victim at a time | Free its resources, **re-run detection**, and repeat until the deadlock is gone. |
| **Time travel** | **Rollback** to a **checkpoint** | A checkpoint is the saved memory image, call stack and resource state, written to disk. It's like reverting in git or a database rollback. It may just lead to the same deadlock again, so try a few times, then switch strategy. |
| **Armageddon** | **Reboot** | Kills everything, stuck or not, but guarantees a valid state. NASA's **Spirit** Mars rover does this. Easy, but the most disruptive. |

## 6. Victim Selection

Random selection sometimes works. An informed choice is better. The victim **doesn't have to be in the cycle**: if P3 holds an instance P1 needs, killing P3 might free both P1 and P2.

Treat it as **minimizing a cost function**. Factors to consider:
1. Priority of the process
2. How long it has run
3. How long it still needs, if known
4. What resources it holds (number and type)
5. Future requests, if known
6. Interactive or background
7. **How many times it has already been a victim**

These usually favour killing **younger** processes:
- Restarting an old process wastes more work.
- Always killing the oldest could **starve** it.
- An aggressive killer could ensure nothing ever finishes, because each process gets killed shortly after it becomes the oldest.

Factor 7 also prevents **starvation**, because the same inputs tend to pick the same victim every time.

### Miscarriages of justice

Detection assumes the worst case (nobody releases anything early), so it can report deadlock when there isn't one, and kill an **innocent** process. That's fine **if restarting has no side effects**. A compiler that gets killed and restarted just takes longer, and the binary is still correct. It's not fine if it asks the user the same question twice.

## 7. Livelock

Sometimes recovery just leads back to the **same impasse** again and again.

**Two-phase-locking philosophers in perfect lockstep:** each one picks up a chopstick, fails to get the other, puts it down, and repeats. Everyone is **busy**, but nobody ever **eats**.

On a real OS, random timing, interrupts and the scheduler usually break the lockstep. But for long-running jobs (hours, not microseconds), deadlock → detect → recover → same deadlock can really repeat.

Livelock is **harder to detect** than deadlock:
- A debugger can show where **deadlocked** threads are blocked.
- **Livelocked** threads look like they're running and working; no work is getting done.

So a good recovery strategy **limits retries**, then switches strategy or calls in a human.

---

## New Functions Introduced

None. Exercise 2 builds a watchdog timer from functions you already know: `pthread_create`, `sleep`, `pthread_cancel` and `exit`.

## Exercises

1. [ex1_detection.md](ex1_detection.md): run the detection algorithm by hand, draw a wait-for graph, and pick victims.
2. [ex2_watchdog.c](ex2_watchdog.c): add a watchdog timer that assumes deadlock if a job takes too long.
