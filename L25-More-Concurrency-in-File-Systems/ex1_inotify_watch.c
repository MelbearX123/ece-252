/*
 * Lecture 25 — Exercise 1: Watch a Directory
 *
 * GOAL
 *   Use inotify to be TOLD when files in a directory change, instead of
 *   checking over and over.
 *
 * WHAT THE PROGRAM SHOULD DO
 *   ./ex1 <directory>
 *   Watch the directory for files being created, modified or deleted.
 *   For each event, print one line like:
 *     created:  notes.txt
 *     modified: notes.txt
 *     deleted:  notes.txt
 *   Stop after MAX_EVENTS events and clean up.
 *
 * THINGS TO FIGURE OUT
 *   - The steps: initialize, add a watch, read events, close.
 *   - Which mask bits do you need? Combine them with |.
 *   - Your read() blocks until something happens. How big should your
 *     buffer be? (It must fit at least one event plus a file name.)
 *   - One read can return SEVERAL events back to back, each a different
 *     size. How far do you move forward to reach the next one?
 *   - Check the event's mask to decide which word to print.
 *
 * COMPILE / RUN
 *   gcc -Wall -Wextra -g ex1_inotify_watch.c -o ex1
 *   mkdir -p watched
 *   ./ex1 watched
 *   In a second terminal:
 *     touch watched/a.txt
 *     echo hi >> watched/a.txt
 *     rm watched/a.txt
 *
 * QUESTIONS
 *   1. Create watched/sub/ and a file inside it. Do you see the file
 *      event? Why or why not?
 *   2. "echo hi >> watched/a.txt" — how many events did it make?
 *   3. Why is this better than checking the directory every second?
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <sys/inotify.h>

#define MAX_EVENTS 10
#define BUF_SIZE ( 10 * ( sizeof( struct inotify_event ) + NAME_MAX + 1 ) )

int main( int argc, char **argv ) {
    if ( argc != 2 ) {
        printf( "Usage: %s <directory>\n", argv[0] );
        return 1;
    }

    int fd = inotify_init();
    int wd = inotify_add_watch(fd, argv[1], IN_CREATE| IN_DELETE| IN_MODIFY);
    char *event_buffer = malloc(BUF_SIZE);

    size_t len = read(fd, event_buffer, BUF_SIZE);

    int i = 0;
    while (i < len) {
        struct inotify_event *event = (struct inotify_event *) &event_buffer[i];

        // event->mask  -> what happened (check it with &)
        // event->name  -> the file name (only there if event->len > 0)
        if (event->mask & IN_CREATE) {
            printf("created:  %s\n", event->name);
        }
        if (event->mask & IN_DELETE) {
            printf("deleted:  %s\n", event->name);
        }
        if (event->mask & IN_MODIFY) {
            printf("modified:  %s\n", event->name);
        }

        i += sizeof(struct inotify_event) + event->len;   // jump to the next event
    }

    free(event_buffer);
    inotify_rm_watch(fd, wd);
    close(fd);

    return 0;
}
