/*
 * Lecture 5 — Exercise 1: fork() Basics
 *
 * GOAL
 *   See fork's return values, and that parent and child have SEPARATE memory.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Start with int x = 10, then fork.
 *   - The child adds 5 to x and prints   [child]  pid=<its pid> x=<x>
 *   - The parent waits for the child to finish, then prints
 *       [parent] pid=<its pid> child=<child's pid> x=<x>
 *   - If fork fails, print an error and return 1.
 *
 * THINGS TO FIGURE OUT
 *   - fork returns three kinds of values. Which one means "I'm the child"?
 *     Which one means "I'm the parent"? Which one means failure?
 *   - In the parent, where do you get the CHILD's pid from?
 *     (Hint: it isn't getpid().)
 *   - How does the parent make sure the child prints first?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_fork_basics.c -o ex1
 *   ./ex1
 *
 * QUESTIONS
 *   The child changed x. Why does the parent still print 10?
 */

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main( void ) {
    int x = 10;
    pid_t pid = fork();
    if (pid < 0) {
        printf("Error");
        return -1;
    } else if (pid == 0) {
        //child
        x += 5;
        printf("[child] pid=%ld x=%d\n", (long)getpid(), x);
        return 0;
    } else {
        wait(NULL);
        printf( "[parent] pid=%ld child=%ld x=%d\n", (long)getpid(), (long)pid, x);
    }
    return 0;
}
