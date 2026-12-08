/*
 * Lecture 6 — Exercise 1: Catch Ctrl-C
 *
 * GOAL
 *   Register a signal handler and use the "set a flag in the handler,
 *   act on it in main" pattern.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Print "working..." once a second forever. When you press Ctrl-C it
 *   should NOT die immediately — it should finish the loop, print
 *   "Caught Ctrl-C, exiting cleanly." and return 0.
 *
 * THINGS TO FIGURE OUT
 *   - How do you tell the OS "run handler() when SIGINT arrives"?
 *   - What is the ONLY thing the handler should do? (Why is printf in a
 *     handler a bad idea?)
 *   - Why is quit declared volatile sig_atomic_t?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_sigint_handler.c -o ex1
 *   ./ex1        (press Ctrl-C)
 */

#include <stdio.h>
#include <signal.h>
#include <unistd.h>

static volatile sig_atomic_t quit = 0;

void handler( int signo ) {
    quit = 1;
}

int main( void ) {
    signal(SIGINT, handler);
    while (!quit) {
        printf("working...\n");
        fflush(stdout);
        sleep(1);
    }
    printf("Caught Ctrl-C, exiting cleanly.\n");
    return 0;
}
