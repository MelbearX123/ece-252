# Lecture 19 — Exercise 1: Detecting Deadlock

For Parts A and B, run the general detection algorithm from the lecture. Show the order you mark processes and **A** after each step. Finish by saying which processes (if any) are deadlocked.

Resource types are (X, Y, Z).

## Part A

```
E = [3, 2, 2]

     C (has)          R (wants)
P1 [ 1 0 1 ]        [ 0 1 0 ]
P2 [ 1 1 0 ]        [ 0 0 1 ]
P3 [ 0 1 0 ]        [ 1 0 0 ]
P4 [ 1 0 0 ]        [ 0 0 1 ]
```

1. Work out **A** first.
2. Run the algorithm. Is there a deadlock?
3. Check: does your final A equal E?

## Part B

```
E = [3, 1, 1]

     C (has)          R (wants)
P1 [ 0 0 1 ]        [ 0 1 0 ]
P2 [ 0 1 0 ]        [ 0 0 1 ]
P3 [ 1 0 0 ]        [ 1 0 0 ]
P4 [ 1 0 0 ]        [ 2 0 0 ]
```

1. Work out **A**, then run the algorithm. Which processes are deadlocked?
2. Can P4 be marked first? Why does the order you try them in not change the final answer?
3. You decide to recover with **murder**. Which process(es) would be sensible victims, and why? After killing your victim, re-run the algorithm. Is the deadlock gone?

## Part C — Wait-for graph

Every resource has one instance.

- P1 holds R1 and requests R2.
- P2 holds R2 and requests R3.
- P3 holds R3 and requests R1.
- P4 requests R2.

1. Draw the **wait-for graph** (processes only).
2. Is there a deadlock? Which processes are in it?
3. Is P4 deadlocked? Is it stuck? What's the difference?

## Part D — Thinking about it

1. The lecture suggests running detection when CPU usage is **low**. Give both reasons.
2. Why do victim-selection policies usually pick **younger** processes?
3. Why is livelock harder to spot in a debugger than deadlock?
