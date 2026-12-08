# Lecture 20 — Advanced Concurrency Problems

Slides: [slides.pdf](slides.pdf)

Four harder synchronization puzzles, mostly from *The Little Book of Semaphores*. A pattern keeps coming up: the **scoreboard**, which is shared variables that every thread checks to decide what to do.

## 1. The Pizza Makers Problem

This is Downey's "cigarette smokers problem" with pizza instead.

- A pizza needs **dough, sauce and cheese**.
- Contestant **A** has unlimited dough, **B** has unlimited sauce, and **C** has unlimited cheese. Each one needs the **other two** ingredients.
- The **host** puts out **two different random ingredients** and posts each one's semaphore. It does this at the start, and again every time a contestant signals `host`.
- **You can't change the host.** It stands for an outside system you don't control.
- Resources should be requested only when needed and taken only by whoever needs them. Threads should only wake up if they can do something useful.

All semaphores start at 0 except `host`, which starts at 1.

### Naive attempt: deadlocks

| Contestant A (dough) | Contestant B (sauce) | Contestant C (cheese) |
|---|---|---|
| `wait( sauce )` | `wait( dough )` | `wait( sauce )` |
| `wait( cheese )` | `wait( cheese )` | `wait( dough )` |
| `make_pizza()` | `make_pizza()` | `make_pizza()` |
| `post( host )` | `post( host )` | `post( host )` |

Suppose the host puts out **sauce and dough**. B grabs the dough and A grabs the sauce. Now both are blocked on cheese, and nobody gets pizza. The problem is that a contestant can't *look* at what's on the table before grabbing, and semaphores don't let you peek.

### Solution: helpers and a scoreboard

Each ingredient gets a **helper** thread. The helpers share booleans `dough_present`, `sauce_present` and `cheese_present` (all false), protected by `mutex`. Each **contestant** has its own semaphore (`contestantA`, and so on), starting at 0.

```
Helper 1 (sauce)                    Helper 2 (dough)          Helper 3 (cheese)
wait( sauce )                       wait( dough )             wait( cheese )
wait( mutex )                       wait( mutex )             wait( mutex )
if dough_present                    if sauce_present          if dough_present
    dough_present = false               sauce_present = false     dough_present = false
    post( contestantC )                 post( contestantC )       post( contestantB )
else if cheese_present              else if cheese_present    else if sauce_present
    cheese_present = false              cheese_present = false    sauce_present = false
    post( contestantA )                 post( contestantB )       post( contestantA )
else                                else                      else
    sauce_present = true                dough_present = true      cheese_present = true
end if                              end if                    end if
post( mutex )                       post( mutex )             post( mutex )
```

- The **first** helper to run just records its ingredient.
- The **second** one sees what's already there and knows exactly which contestant needs this pair, so it posts that contestant.

The contestants become trivial:

```
Contestant A
wait( contestantA )
get_sauce(); get_cheese()
make_pizza()
post( host )
```

### Generalized: the host doesn't wait to be asked

If the host puts out ingredients **periodically**:
- Remove the `post( host )` lines.
- Change the booleans to **counters** `num_dough`, `num_sauce` and `num_cheese` (starting at 0).
- `x_present = false` becomes `num_x--`, and `x_present = true` becomes `num_x++`.

This is the **scoreboard** pattern: shared variables showing the state of the system, which each thread reads to decide how to act.

## 2. The Barbershop Problem

Dijkstra's. The shop has a waiting room with **n chairs** plus one barber chair.

- No customers: the barber **sleeps**.
- Customer arrives and **every chair is full**: the customer **leaves**.
- Barber busy, but a chair is free: the customer **sits and waits**.
- Barber asleep: the customer **wakes** him.
- Exactly **one** customer at a time is in `get_hair_cut()`, while the barber runs `cut_hair()`.

Shared state:
- `customers = 0`, protected by `mutex` (1)
- Semaphores `customer` (0) and `barber` (0)

| Customer | Barber |
|----------|--------|
| `wait( mutex )` | `wait( customer )` |
| `if customers == n+1` | `post( barber )` |
| &nbsp;&nbsp;`post( mutex )` ← **don't forget!** | `cut_hair()` |
| &nbsp;&nbsp;`return` | |
| `customers++` | |
| `post( mutex )` | |
| `post( customer )` | |
| `wait( barber )` | |
| `get_hair_cut()` | |
| `wait( mutex )` | |
| `customers--` | |
| `post( mutex )` | |

The slides write `signal` where these notes use `post`. They mean the same thing.

- `n + 1` counts the **n** waiting chairs plus the person **in the barber chair**.
- If a customer who leaves forgot to unlock `mutex`, **nobody** could ever enter again.
- `customer` wakes the barber, **and** its value counts how many customers are waiting.
- **No deadlock:** there are no nested waits.
- **No starvation:** the waiting room is limited, so everyone who sits down eventually gets served.
- **A subtle gap:** nothing makes the barber wait for the current customer to *finish* `get_hair_cut()` before he calls the next one forward. Downey's full version adds two more semaphores (`customerDone`, `barberDone`) so that each haircut ends with a rendezvous.

**The lesson for real services:** any service has a capacity. When it's overloaded, **say so** ("busy, try later") so clients can retry or go elsewhere, instead of making them wait forever.

## 3. Escape from Hoth

The Rebels evacuate on **transports**. Each transport needs an escort of **one pair of X-Wing fighters**, and a pair counts as a single unit.

- Fighters and transports must **pair up** themselves.
- Only **one group launches at a time**.
- The transport is slower, so the next group can't go until the transport has finished `launch()`.

Shared state:
- Scoreboard counters `fighters = 0` and `transports = 0`
- `mutex` (1), `fighter_queue` (0), `transport_queue` (0)

| Fighters | Transport |
|----------|-----------|
| `wait( mutex )` | `wait( mutex )` |
| `if transports > 0` | `if fighters > 0` |
| &nbsp;&nbsp;`transports--` | &nbsp;&nbsp;`fighters--` |
| &nbsp;&nbsp;`post( transport_queue )` | &nbsp;&nbsp;`post( fighter_queue )` |
| `else` | `else` |
| &nbsp;&nbsp;`fighters++` | &nbsp;&nbsp;`transports++` |
| &nbsp;&nbsp;`post( mutex )` | &nbsp;&nbsp;`post( mutex )` |
| &nbsp;&nbsp;`wait( fighter_queue )` | &nbsp;&nbsp;`wait( transport_queue )` |
| `end if` | `end if` |
| `launch()` | `launch()` |
| | `post( mutex )` |

**Strange-looking part:** when fighters find a transport waiting, they **don't** post `mutex`. The **transport always posts it after its launch**. So the mutex does two jobs:
1. It protects the counters.
2. It **keeps the whole group on the launch pad** until the transport has launched, so only one group launches at a time.

Whoever arrives second is the one who passes the mutex along: the transport, as it finishes.

- **No deadlock:** each thread posts `mutex` before waiting on its queue, so there are no nested waits.
- **No starvation:** as long as the numbers of fighters and transports match.

## 4. Building H₂O

Two kinds of thread, `oxygen()` and `hydrogen()`. Water needs **2 H + 1 O**. Each thread calls `bond()`, and **all three threads of one molecule must call `bond()` before any thread from the next molecule does**. Threads don't need to know *which* atoms they're paired with.

This combines the scoreboard (counters `oxygen` and `hydrogen`) with a **barrier of 3** (the barrier from Lecture 14, in C).

```c
void *oxygen( void *ignore ) {
    sem_wait( &bond_s );                 /* used like a mutex */
    oxygen++;
    if ( hydrogen >= 2 ) {
        sem_post( &hydrogen_queue );
        sem_post( &hydrogen_queue );
        hydrogen -= 2;
        sem_post( &oxygen_queue );
        oxygen--;
    } else {
        sem_post( &bond_s );
    }
    sem_wait( &oxygen_queue );
    bond();
    barrier_enter();
    barrier_exit();
    sem_post( &bond_s );                 /* the slide says &bond: see below */
    pthread_exit( NULL );
}

void *hydrogen( void *ignore ) {
    sem_wait( &bond_s );
    hydrogen++;
    if ( hydrogen >= 2 && oxygen >= 1 ) {
        sem_post( &hydrogen_queue );
        sem_post( &hydrogen_queue );
        hydrogen -= 2;
        sem_post( &oxygen_queue );
        oxygen--;
    } else {
        sem_post( &bond_s );
    }
    sem_wait( &hydrogen_queue );
    bond();
    barrier_enter();
    barrier_exit();
    pthread_exit( NULL );
}
```

- `bond_s` starts at 1. `oxygen_queue` and `hydrogen_queue` start at 0 (locked). The barrier has `barrier_N = 3`.
- If the arriving atom **completes** a molecule, it releases two H and one O from the queues. Otherwise it gives back `bond_s` and gets in line.
- The arriving thread might release atoms **ahead** of it in line rather than itself. That's fine, since one water molecule is as good as another.
- **Why only oxygen posts `bond_s` at the end:** when the last needed atom arrives, it does **not** post `bond_s`, so the next molecule is held back. One thread from the molecule must post it after the barrier. Each molecule has exactly one oxygen, so oxygen gets the job. If hydrogen did it, it would be posted twice.

> **Errata in the slides:**
> - The oxygen code posts `&bond`, but `bond` is the function. It should be `&bond_s`.
> - `main` shows `sem_destroy` right after "thread creation not shown". The threads must be **joined** before anything is destroyed.

---

## New Functions Introduced

None. It's all semaphores and mutexes from Lectures 13–15.

## Exercises

1. [ex1_barbershop.c](ex1_barbershop.c): implement the barbershop. Customers who find it full leave.
2. [ex2_hoth.c](ex2_hoth.c): pair up fighters and transports so exactly one group launches at a time.
