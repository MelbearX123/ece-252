/*
 * Lecture 24 — Exercise 1: Record Locking
 *
 * GOAL
 *   Use fcntl to write-lock just ONE record (byte range) of a file, so
 *   different processes can work on different records at the same time.
 *
 * WHAT'S PROVIDED
 *   "records.dat" holds NUM_RECORDS fixed-size records of RECORD_SIZE
 *   bytes each (main creates it if it's missing). The program takes a
 *   record number on the command line.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./ex1 <k>
 *   - Try to write-lock ONLY the bytes of record k. Do NOT wait if
 *     someone else has it.
 *   - If you got it: print  "pid <your pid>: locked record <k>",
 *     hold it for HOLD_SECONDS, unlock it, print "unlocked", and exit.
 *   - If you didn't: find out which process is holding it and print
 *       "pid <your pid>: record <k> is locked by pid <other pid>"
 *     then exit with status 1.
 *
 * THINGS TO FIGURE OUT
 *   - Which bytes does record k cover? Fill in the struct flock to
 *     match: type, where to measure from, start, length.
 *   - Which fcntl command tries without waiting? Which one asks "who
 *     is blocking me?"
 *   - fcntl overwrites your struct flock. Reset it before reusing it.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_record_lock.c -o ex1
 *   In two terminals at about the same time:
 *     ./ex1 2        and     ./ex1 2       (second one should be refused)
 *     ./ex1 2        and     ./ex1 3       (both should succeed)
 *
 * QUESTIONS
 *   1. Why shouldn't you use F_GETLK to decide whether to go ahead?
 *   2. What would change if you used F_SETLKW instead?
 *   3. These locks are "advisory". What happens if a third program just
 *      opens records.dat and writes to record 2 without locking?
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define FILENAME "records.dat"
#define NUM_RECORDS 10
#define RECORD_SIZE 64
#define HOLD_SECONDS 10

void make_file_if_missing( void ) {
    int fd = open( FILENAME, O_CREAT | O_EXCL | O_WRONLY, 0644 );
    if ( fd == -1 ) {
        return;                         /* already exists */
    }
    char record[RECORD_SIZE] = { 0 };
    for ( int i = 0; i < NUM_RECORDS; i++ ) {
        write( fd, record, RECORD_SIZE );
    }
    close( fd );
}

int main( int argc, char **argv ) {
    if ( argc != 2 ) {
        printf( "Usage: %s <record 0-%d>\n", argv[0], NUM_RECORDS - 1 );
        return 1;
    }
    int k = atoi( argv[1] );
    make_file_if_missing();

    int fd = open( FILENAME, O_RDWR );
    if ( fd == -1 ) {
        perror( "open" );
        return 1;
    }

    /* TODO */
    struct flock fl;
    fl.l_type = F_WRLCK;
    fl.l_start = (off_t)k * RECORD_SIZE;
    fl.l_whence = SEEK_SET;
    fl.l_len = RECORD_SIZE;

    if (fcntl(fd, F_SETLK, &fl) != -1) {
        printf("pid %ld: locked record %d\n", (long)getpid(), k);
        sleep(HOLD_SECONDS);
        fl.l_type = F_UNLCK;
        fl.l_start = (off_t)k * RECORD_SIZE;
        fl.l_whence = SEEK_SET;
        fl.l_len = RECORD_SIZE;
        fcntl(fd, F_SETLK, &fl);
        printf("Unlocked\n");
    } else {
        fl.l_type = F_WRLCK;
        fl.l_start = (off_t)k * RECORD_SIZE;
        fl.l_whence = SEEK_SET;
        fl.l_len = RECORD_SIZE;
        fcntl(fd, F_GETLK, &fl);
        printf("pid %ld: record %d is locked by pid %ld\n", (long)getpid(), k, (long)fl.l_pid);
        close(fd);
        return 1;
    }
    close( fd );
    return 0;
}
