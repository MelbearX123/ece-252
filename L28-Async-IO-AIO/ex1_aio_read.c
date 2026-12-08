/*
 * Lecture 28 — Exercise 1: Read While You Work
 *
 * GOAL
 *   Start an asynchronous read with AIO, keep doing other work while it's
 *   in progress, then collect the result.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./ex1 <file>
 *   - Start reading (up to MAX_SIZE bytes of) the file asynchronously.
 *   - While the read is still in progress, keep calling do_other_work()
 *     (it's provided) and count how many times you called it.
 *   - When the read is done, print
 *       did other work <n> times while reading
 *       read <bytes> bytes:
 *       <the contents>
 *   - If the read failed, print the reason instead.
 *
 * THINGS TO FIGURE OUT
 *   - What has to be in the control block before you start? Why zero it
 *     out first?
 *   - How do you check "still in progress" vs "done" vs "failed"?
 *   - Where do you get the number of bytes actually read? When are you
 *     allowed to ask, and how many times?
 *   - The buffer gets raw bytes. What do you need before printing it as
 *     a string?
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_aio_read.c -o ex1 -lrt
 *   ./ex1 ex1_aio_read.c
 *   ./ex1 nosuchfile
 *
 * QUESTIONS
 *   1. The count is probably small for a small file. Why might it even be
 *      0? Try a big file (e.g. /usr/bin/gcc with a bigger MAX_SIZE).
 *   2. Replace the "keep working" loop with aio_suspend. What changes
 *      about CPU usage, and when would each version make sense?
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <aio.h>

#define MAX_SIZE 4096

void do_other_work( void ) {
    usleep( 10 );             /* pretend to do something useful */
}

int main( int argc, char **argv ) {
    if ( argc != 2 ) {
        printf( "Usage: %s <file>\n", argv[0] );
        return 1;
    }

    /* TODO */

    return 0;
}
