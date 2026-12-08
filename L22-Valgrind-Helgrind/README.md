# Lecture 22 — Of Asgard & Hel (Valgrind and Helgrind)

Slides: [slides.pdf](slides.pdf)

In Norse mythology, **Valgrind** is the gate to Valhalla, which only the worthy may pass, and **Helgrind** is the gate to Hel, where the dead go. ("-grind" is pronounced like "grinned".) In programming, these are **analysis tools** for C/C++ programs:

- Your program runs **under the supervision** of the tool. It runs **much slower** than normal, but every memory access, allocation and lock is checked.
- **Compile with `-g`** so the reports have useful stack traces with file names and line numbers.
- This lecture was mostly live demos, so the way to learn it is to run the tools yourself. That's what the exercises are for.

> **Setup (WSL):** `sudo apt install valgrind`

## 1. Valgrind (Memcheck)

`valgrind` runs the **memcheck** tool by default. It intercepts every memory read and write, and every `malloc`/`free` (and `new`/`delete`). It reports:

- Use of **uninitialized** memory
- Reading or writing **off the end** of an array or heap block
- **Memory leaks** (memory you never freed)
- **Bad frees**: double free, or freeing something that wasn't malloc'd
- Misuse of C library functions, like overlapping `memcpy`
- **Use after free**
- Asking for an invalid number of bytes (negative!)

Errors are printed to the console **as they happen**, with a stack trace.

```bash
gcc -Wall -g prog.c -o prog
valgrind ./prog
valgrind --leak-check=full ./prog       # where each leaked block was allocated
```

The goal:

```
==8476== All heap blocks were freed -- no leaks are possible
```

`--leak-check=full` tells you **where the leaked memory was allocated**. It can't tell you where the `free` should go; that's up to you.

### Reading the leak summary

| Category | Meaning |
|----------|---------|
| **Definitely lost** | A clear leak: nothing points to the block any more. **Fix it.** |
| **Indirectly lost** | Lost because the thing pointing to it was lost. For example, you lost the head of a linked list, so the rest of the list is indirectly lost. Fixing the definitely lost blocks usually fixes these. |
| **Possibly lost** | Probably a leak, unless you're doing unusual things like pointing into the middle of a block. |
| **Still reachable** | Still allocated at exit, but you still had a pointer to it. Not lost, but could have been freed. |
| **Suppressed** | Errors you've told Valgrind to ignore. |

### What's in your control?

Sometimes the stack trace barely involves your code: it's all inside thread creation or a library. Ask yourself:
- Is there a **cleanup call** for that library that I forgot? For example, `curl_global_cleanup()` or `freeaddrinfo()`.
- Or is it genuinely **outside your control**?

Use your judgement. Software is complicated.

## 2. Helgrind

Splitting a program into threads can make it faster, but it also opens the door to a lot of new bugs, and humans are bad at parallel thinking. A program that's fast and wrong is less useful than one that's slow and correct. **Helgrind** checks your use of **POSIX pthreads** and finds common concurrency mistakes. It **can't prove** your program is correct.

```bash
gcc -Wall -g -pthread prog.c -o prog
valgrind --tool=helgrind ./prog
valgrind --tool=helgrind --read-var-info=yes ./prog   # also names the variables involved
```

It reports three categories of error.

### 1. Misuse of the pthreads API

- Unlocking a mutex that isn't locked
- Freeing memory that contains a locked mutex
- A thread exiting while still holding a lock
- …and many more

### 2. Lock ordering problems (potential deadlock)

| Thread P | Thread Q |
|----------|----------|
| `wait( a )` | `wait( b )` |
| `wait( b )` | `wait( a )` |

Helgrind builds a **directed graph of lock acquisitions**. When a new acquisition would create a **cycle**, it reports a potential deadlock, **even if this particular run didn't actually deadlock**.

It treats the **first** order it saw as "correct" and reports the other one. But all that really matters is **consistency** (Lecture 18), so you can change either order to match the other.

### 3. Data races

Helgrind watches everything that creates an ordering between threads: lock/unlock, post/wait, signal, create/join and so on. It builds those orderings into a graph. Two threads accessing the same memory **with no ordering path between them**, where **at least one is a write**, is a **race**. (Two reads can't conflict.)

With `--read-var-info=yes` it tells you which variable is involved:

```
==10454== Location 0x60104c is 0 bytes inside global var "var"
==10454== declared at datarace.c:3
```

Helgrind tells you **where** the problem is. It's up to you to decide **how** to fix it (semaphore, mutex, condition variable…), like a complainer who never suggests a fix.

---

## New Tools Introduced

| Command | Purpose |
|---------|---------|
| `valgrind ./prog` | Run under memcheck: memory errors and leak summary |
| `valgrind --leak-check=full ./prog` | Also show where each leaked block was allocated |
| `valgrind --tool=helgrind ./prog` | Check pthread API misuse, lock ordering, and data races |
| `valgrind --tool=helgrind --read-var-info=yes ./prog` | Same as above, plus variable names in race reports |

No new C functions.

## Exercises

1. [ex1_memcheck.c](ex1_memcheck.c): run memcheck on a buggy program, match each report to its bug, and fix them all.
2. [ex2_helgrind.c](ex2_helgrind.c): run Helgrind on a threaded program with a race and a lock-ordering problem, and fix both.
