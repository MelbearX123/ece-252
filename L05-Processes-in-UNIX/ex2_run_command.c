/*
 * Lecture 5 — Exercise 2: Run a Command
 *
 * GOAL
 *   Combine fork + exec + wait — the core of every shell.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   The child runs  ls -l . The parent waits for it, then prints
 *     child exited with code <exit code>
 *
 * THINGS TO FIGURE OUT
 *   - Which exec variant searches the PATH for you and takes the
 *     arguments as a list? What must the list end with?
 *   - If exec RETURNS at all, something went wrong. What should the
 *     child do then?
 *   - wait gives you a status number, but that's not the exit code
 *     directly. Which macro pulls the exit code out of it?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_run_command.c -o ex2
 *   ./ex2
 *
 * QUESTIONS
 *   Change "ls" to "nosuchprogram". What exit code does the parent see?
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main( void ) {
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    } else if (pid == 0) {
        //child
        execlp( "ls", "ls", "-l", ".", (char *) NULL );
        // execlp( "nosuchthing.", (char *) NULL );
        perror( "execlp" );
        exit( 1 );
    } else {
        //parent
        int status;
        wait(&status);
        printf( "Child exited with exit code: %d\n", WEXITSTATUS(status));
    }
    return 0;
}
