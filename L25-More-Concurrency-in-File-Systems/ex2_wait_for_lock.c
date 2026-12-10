/*
 * Lecture 25 — Exercise 2: Wait for the Lock File
 *
 * GOAL
 *   Combine Lecture 24's lock file with inotify: if the lock is taken,
 *   SLEEP until the lock file is deleted instead of busy-waiting.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./ex2
 *   - Try to create LOCK_FILE so that it fails if the file already exists.
 *   - If you created it, you hold the lock: write your pid into it, close
 *     it, print "pid <pid>: got the lock", "work" for WORK_SECONDS, then
 *     delete the file to unlock and print "pid <pid>: released the lock".
 *   - If it already existed, print "pid <pid>: waiting for the lock",
 *     block until the lock file is deleted, then try again.
 *
 * THINGS TO FIGURE OUT
 *   - Which inotify event means "the file I'm watching was deleted"?
 *   - What happens if the file is deleted between your failed create and
 *     your add_watch? (Check add_watch's return value.)
 *   - After you wake up, why try again instead of assuming the lock is
 *     yours? Think about three copies running at once.
 *   - Clean up the watch and the inotify fd each time round the loop.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex2_wait_for_lock.c -o ex2
 *   Run it in two or three terminals at about the same time.
 *
 * QUESTIONS
 *   1. While a copy is waiting, check it with  top  or  ps -o pid,stat,cmd.
 *      Is it using CPU? Compare with the rename loop in Lecture 24.
 *   2. Kill the lock holder with Ctrl-C. What happens to the waiters?
 *      How could you find out who was holding the lock?
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/inotify.h>

#define LOCK_FILE "file.lock"
#define WORK_SECONDS 5

int main( void ) {
    int lockFD;
    bool our_turn = false;

    while ( !our_turn ) {
        lockFD = open( LOCK_FILE, O_CREAT | O_EXCL | O_WRONLY, 0644 );
        if ( lockFD == -1 ) {
            printf( "pid %d: waiting for the lock\n", getpid() );
            int notifyFD = inotify_init( );
            int watched = inotify_add_watch( notifyFD, LOCK_FILE, IN_DELETE_SELF );
            if ( watched == -1 ) {
                close( notifyFD );
                continue;
            }

            int buffer_size = sizeof( struct inotify_event ) + strlen( LOCK_FILE ) + 1;
            char *event_buffer = malloc( buffer_size );
            read( notifyFD, event_buffer, buffer_size );
            free( event_buffer );
            inotify_rm_watch( notifyFD, watched );
            close( notifyFD );
        } else {
            char *pid = malloc( 32 );
            memset( pid, 0, 32 );
            int bytes_of_pid = sprintf( pid, "%d", getpid() );
            write( lockFD, pid, bytes_of_pid );
            free( pid );
            close( lockFD );
            our_turn = true;
        }
    }

    printf( "pid %d: got the lock\n", getpid() );
    sleep( WORK_SECONDS );
    remove( LOCK_FILE );
    printf( "pid %d: released the lock\n", getpid() );
    return 0;
}
