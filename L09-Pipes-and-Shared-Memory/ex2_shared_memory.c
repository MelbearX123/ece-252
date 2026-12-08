/*
 * Lecture 9 — Exercise 2: Shared Memory
 *
 * GOAL
 *   Use shmget / shmat / shmdt / shmctl so a child can hand a result back
 *   to its parent.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Create a shared int, set it to 0, then fork. The child stores 252 in
 *   it and exits. The parent waits, then prints   parent sees 252
 *   and cleans up so the segment doesn't linger (check with  ipcs -m).
 *
 * THINGS TO FIGURE OUT
 *   - Create and attach the segment before or after fork?
 *   - How big does the segment need to be?
 *   - Detaching and removing are different things. Who should do which?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_shared_memory.c -o ex2
 *   ./ex2
 *
 * QUESTIONS
 *   In Lecture 5 ex1 the child's change to x was NOT seen by the parent.
 *   Why is this one different?
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>

int main( void ) {
    /* TODO */
    return 0;
}
