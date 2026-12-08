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
    /* TODO */
    (void) x;
    return 0;
}
