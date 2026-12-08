/*
 * Lecture 6 — Exercise 2: A Message Queue Between Parent and Child
 *
 * GOAL
 *   Use msgget / msgsnd / msgrcv / msgctl.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   Create a private message queue, then fork.
 *   - The child sends one message (type 1, text "hello from child") and exits.
 *   - The parent receives it, prints   parent got: <text>
 *     waits for the child, and removes the queue so it doesn't linger.
 *
 * THINGS TO FIGURE OUT
 *   - Create the queue BEFORE forking. Why does that matter?
 *   - The size you pass to msgsnd/msgrcv is the size of the TEXT part,
 *     not the whole struct.
 *   - You can't assign a string with = into a char array. How do you
 *     copy text into m.text?
 *   - Which msgctl command deletes the queue?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_message_queue.c -o ex2
 *   ./ex2
 *   ipcs -q       (the queue should be gone afterwards)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/wait.h>

struct msg {
    long mtype;
    char text[64];
};

int main( void ) {
    /* TODO */
    return 0;
}
