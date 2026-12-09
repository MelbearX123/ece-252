# Lecture 17 — Exercise 2: Spotting Deadlock

## Part A — The four conditions

For each scenario, say which of the four deadlock conditions (mutual exclusion, hold-and-wait, no preemption, circular wait) are present. Then say whether it **is** deadlocked, **could** deadlock, or **can't** deadlock.

1. Two threads each `pthread_mutex_lock` the **same single** mutex, do some work, and unlock it.
- Mutex, no preemption present
- Cannot deadlock, only one mutex

2. Thread P locks `a` then `b`. Thread Q locks `b` then `a`. Right now P holds `a` and is waiting for `b`, and Q holds `b` and is waiting for `a`.

- Mutex, hold-and-wait, no preemption, circular wait
- Deadlock is present

3. The four cars at the four-way stop from the lecture have all driven into the intersection at once.
- Mutex, hold-and-wait, no preemption, circular wait
- Deadlock is present


4. Every philosopher uses the trylock version: if she can't get both chopsticks, she puts down what she has.
- Mutex, no preemption
- Deadlock not possible

## Part B — Resource allocation graphs

Each resource has **one** instance unless stated otherwise. For each state: draw the graph (circles for processes, boxes for resources, request and assignment edges), say whether there's a cycle, and say whether the processes are deadlocked.

1. P1 holds R1 and requests R2. P2 holds R2 and requests R3. P3 holds R3.
- no cycle, no deadlock
2. Same as 1, but now P3 also requests R1.
- yes cycle, deadlock yes
3. R1 has **two** instances. P1 holds one instance of R1 and requests R2. P2 holds R2 and requests R1. P3 holds the other instance of R1 and isn't requesting anything.
- yes cycle, deadlock not yet

## Part C — Thinking about it

1. In B3 there's a cycle. Why isn't that deadlock? What has to happen for P1 and P2 to make progress?
2. Two-phase locking works with `pthread_mutex_trylock` but not with `pthread_mutex_lock`. Why?
3. Why can't you just remove mutual exclusion to get rid of deadlock?
