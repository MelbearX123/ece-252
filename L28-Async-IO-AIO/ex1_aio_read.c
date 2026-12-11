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

    int count = 0;
    char *buf = malloc(MAX_SIZE);
    memset(buf, 0, MAX_SIZE);

    int fd = open(argv[1], O_RDONLY);
    if (fd == -1) {
        perror("open");
        free(buf);
        return 1;
    }
    struct aiocb cb;
    memset(&cb, 0, sizeof(struct aiocb));
    cb.aio_nbytes = MAX_SIZE;
    cb.aio_fildes = fd;
    cb.aio_offset = 0;
    cb.aio_buf = buf;
    aio_read(&cb);

    while (aio_error(&cb) == EINPROGRESS) {
        do_other_work();
        count++;
    }
    if (aio_error(&cb) == 0) {
        size_t bytes_read = aio_return(&cb);
        printf("did other work %d times while reading\n", count);
        printf("read %zd bytes\n", bytes_read);
        printf("%s\n", buf);
    } else {
        /* aio_error gives back an errno-style number (ENOENT, EBADF, ...),
           and strerror turns it into a readable message */
        printf("read failed: %s\n", strerror(aio_error(&cb)));
    }

    return 0;
}
