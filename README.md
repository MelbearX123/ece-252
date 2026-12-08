# ECE 252 — Lecture Study Notes & Exercises

One folder per lecture. Each folder contains:

- `README.md` — the core content of the lecture explained in depth, plus a table of every new function / system call introduced.
- `ex1_*`, `ex2_*` — two short exercises per lecture. `.c` files have the task in the header comment and starter code with `TODO`s. `.md` files are pen-and-paper or command-line exercises.
- `old-exercises/` — the original, longer exercise sets, kept for extra practice later (L01–L10).
- `slides.pdf` — the lecture slides (L11 onward).

| # | Folder | Topic |
|---|--------|-------|
| 1 | [L01-Introduction-and-C-Toolkit](L01-Introduction-and-C-Toolkit/) | OS background, concurrency, C refresher |
| 2 | [L02-Interrupts-and-System-Calls](L02-Interrupts-and-System-Calls/) | Interrupts, traps, user/kernel mode, `read` |
| 3 | [L03-The-File-System](L03-The-File-System/) | Files, `fopen` modes, seeking, locking, permissions, links |
| 4 | [L04-Processes](L04-Processes/) | PCB, process lifecycle, 5- and 7-state models |
| 5 | [L05-Processes-in-UNIX](L05-Processes-in-UNIX/) | `fork`, `exec`, `wait`, signals |
| 6 | [L06-Inter-Process-Communication](L06-Inter-Process-Communication/) | IPC models, signal handlers, message queues |
| 7 | [L07-Sockets](L07-Sockets/) | Sockets, byte order, addresses, connect/bind/listen/accept |
| 8 | [L08-Network-Communication](L08-Network-Communication/) | `send`/`recv`, UDP, serialization, libcurl |
| 9 | [L09-Pipes-and-Shared-Memory](L09-Pipes-and-Shared-Memory/) | Pipes, FIFOs, System V shared memory, `mmap` |
| 10 | [L10-Threads](L10-Threads/) | Threads vs processes, pthreads |
| 11 | [L11-Threads-and-Concurrency](L11-Threads-and-Concurrency/) | Cancellation and cleanup handlers, time slicing, Amdahl's law |
| 12 | [L12-Concurrency-Synchronization-Atomicity](L12-Concurrency-Synchronization-Atomicity/) | Serialization, mutual exclusion, atomicity, critical sections, test-and-set |
| 13 | [L13-Semaphores](L13-Semaphores/) | Binary and counting semaphores, mutexes, `sem_wait`/`sem_post` |
| 14 | [L14-Synchronization-Patterns](L14-Synchronization-Patterns/) | Signalling, rendezvous, multiplex, barrier, turnstile, reusable barrier |
| 15 | [L15-Producer-Consumer](L15-Producer-Consumer/) | Bounded buffer, `pthread_mutex_*` |
| 16 | [L16-Readers-Writers](L16-Readers-Writers/) | Light switch, writer starvation, `pthread_rwlock_*`, search-insert-delete |
| 17 | [L17-Deadlock](L17-Deadlock/) | Dining philosophers, four conditions, resource allocation graphs, prevention, `trylock` |
| 18 | [L18-Deadlock-Avoidance](L18-Deadlock-Avoidance/) | Resource ordering, safe states, banker's algorithm |
| 19 | [L19-Deadlock-Detection-Recovery](L19-Deadlock-Detection-Recovery/) | Wait-for graphs, detection algorithm, watchdogs, recovery, livelock |
| 20 | [L20-Advanced-Concurrency-Problems](L20-Advanced-Concurrency-Problems/) | Pizza makers, barbershop, Hoth, H₂O, the scoreboard pattern |
| 21 | [L21-Condition-Variables-Monitors-Atomics](L21-Condition-Variables-Monitors-Atomics/) | `pthread_cond_*`, monitors, GCC atomics, spinlocks |
| 22 | [L22-Valgrind-Helgrind](L22-Valgrind-Helgrind/) | Memcheck and Helgrind |
| 23 | [L23-Byzantine-Generals](L23-Byzantine-Generals/) | Agreement with faulty participants, vote tables |
| 24 | [L24-Concurrency-in-File-Systems](L24-Concurrency-in-File-Systems/) | Inodes, `fcntl` record locks, `lockf`, lock files with `O_EXCL`/`rename` |
| 25 | [L25-More-Concurrency-in-File-Systems](L25-More-Concurrency-in-File-Systems/) | Transactions, inotify, journalling (ZFS, APFS, NTFS) |
| 26 | [L26-Async-IO-select-poll](L26-Async-IO-select-poll/) | Non-blocking sockets, `select`, `pselect`, `poll` |
| 27 | [L27-Async-IO-cURL](L27-Async-IO-cURL/) | cURL multi interface |
| 28 | [L28-Async-IO-AIO](L28-Async-IO-AIO/) | POSIX AIO: `aio_read`, `aio_suspend`, callbacks, `lio_listio` |
| 29 | [L29-Event-Driven-IO-libevent](L29-Event-Driven-IO-libevent/) | libevent: event bases, events, the event loop, bufferevents |

## Setup (WSL)

This repo lives inside WSL at `~/projects/learn/ece-252`, so everything runs natively on Linux. Keep it in the WSL file system (not under `/mnt/c/...`), where builds are faster and file permissions behave properly.

Install the tools once:

```bash
sudo apt update && sudo apt install build-essential gdb valgrind strace libcurl4-openssl-dev libevent-dev netcat-openbsd
```

To open the folder in VS Code from WSL, run `code .` (needs the WSL extension). From Windows Explorer the files are at `\\wsl$\Ubuntu\home\<you>\projects\learn\ece-252`.

Course work is graded on **ecelinux** (`ssh <userid>@ecelinux.uwaterloo.ca`). Test there before submitting anything.

## Compiling

Default for every exercise:

```bash
gcc -Wall -Wextra -g ex1_something.c -o ex1
```

Extra flags where needed:

- Threads and anything with semaphores/mutexes (L10–L22, L28 ex2): add `-pthread`
- libcurl (L08, L27): add `-lcurl`
- POSIX AIO (L28): add `-lrt`
- libevent (L29): add `-levent`

Flags that name a library (`-lcurl`, `-lrt`, `-levent`) go **at the end** of the command, after the `.c` file.

Run memory-related exercises under `valgrind --leak-check=full ./ex1` to catch leaks and invalid accesses.

For the socket exercises (L07, L08, L26, L29), run the server in one WSL terminal and connect from a second one with `nc localhost 2520`.
