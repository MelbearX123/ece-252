# Lecture 18 — Exercise 2: Safe or Unsafe?

For each question, show your work: the order you let processes finish, and what's available after each one finishes.

## Part A — One resource type

There are **12** instances of one resource.

| Process | Has | Max |
|---------|-----|-----|
| A | 5 | 10 |
| B | 2 | 4 |
| C | 2 | 9 |

1. How many instances are free? What does each process still need?
- Currently 3 instances are free. A need 5, B needs 2, C needs 7
2. Is this state safe? If so, give a safe sequence.
- Give B 2, free up 4 (available 5), give A 5, free up 10, give C 7, all done
3. Starting again from the table above, C asks for **1** more instance. If the OS grants it, is the new state safe? Should the OS grant it?
- No the new state is not safe because there wouldn't be enough resources to fulfill A

## Part B — The banker's algorithm with three resource types

Resource types are (X, Y, Z). **E = (6, 4, 5)**.

| Process | Assigned (X Y Z) | Max (X Y Z) |
|---------|------------------|-------------|
| P1 | 1 0 1 | 3 2 2 |
| P2 | 2 1 0 | 2 2 1 |
| P3 | 0 1 1 | 2 3 3 |
| P4 | 1 1 1 | 1 2 3 |

1. Work out the **still-needed** matrix, **P** (possessed) and **A** (available).

| Process | Needed (X Y Z) |
|---------|----------------|
| P1 | 2 2 1 | 
| P2 | 0 1 1 |
| P3 | 2 2 2 |
| P4 | 0 1 2 |

P = (4, 3, 3), A = (2, 1, 2)

2. Is this state safe? Give a safe sequence.
- Yes the state is safe

3. **What-if:** P1 requests (1, 0, 1). If it's granted, is the state still safe? Should it be granted?
4. **What-if:** starting again from the original table, P3 requests (2, 1, 0). If it's granted, is the state still safe? Should it be granted?

## Part C — Thinking about it

1. Your answer to B4 is "unsafe". Does that mean the processes **will** deadlock if the OS grants it? Why or why not?
2. Give two reasons the lecture says the banker's algorithm is almost never used in real operating systems.
