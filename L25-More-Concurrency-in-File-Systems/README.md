# Lecture 25 — More Concurrency in File Systems

Slides: [slides.pdf](slides.pdf)

This lecture covers three things:
- a different model for sharing data: **copy-modify-merge** with **transactions**
- **inotify**, a Linux way to be **told** when files change
- how real file systems (ZFS, APFS, NTFS) stay **consistent** through crashes

## 1. Copy-Modify-Merge and Transactions

So far the model has been **lock-modify-unlock**. Version control (git, svn) uses **copy-modify-merge** instead:
1. You and your lab partner each get a **copy**.
2. You **modify** your copies separately.
3. Then you **merge**.

A **transaction** is a group of operations that must be treated as **one indivisible unit**: all of it happens, or none of it does. Nothing is left half-done, and nobody sees an in-between state. That's the same worry as `x++` being three steps, scaled up.

A transaction:
1. **begin transaction**
2. Write the planned operations to a **log**.
3. Carry them out.
4. **end transaction**: if everything worked, mark it successful in the log.

When changes conflict:
- In **version control**, a merge conflict stops the merge until a human resolves it.
- In a **file system**, the **last write wins**.

## 2. inotify: Being Told About File Changes

A **Linux-only** API. You register interest in files or directories, and the kernel tells you when **events** happen to them. You don't have to poll.

Steps:
1. `inotify_init()` creates the watch structure and gives you a **file descriptor** for it.
2. `inotify_add_watch()` adds each file or directory you care about. `inotify_rm_watch()` removes one.
3. `read()` on the fd collects events. It **blocks** until at least one event arrives, and may return several.
4. `close()` the fd when you're done, which cleans everything up.

```c
#include <sys/inotify.h>
int inotify_init( void );                                              /* returns an fd */
int inotify_add_watch( int fd, const char *pathname, uint32_t mask );  /* returns a watch descriptor (wd) */
int inotify_rm_watch( int fd, int wd );
```

- You need **read permission** on whatever you watch.
- **Not recursive:** watching a directory covers the files in it, but not its subdirectories.
- Adding the same path again with a different mask **replaces** the mask.
- **Keep the wd** that `add_watch` returns. You need it to remove the watch.

### Events (the mask)

There are about 23 events. Combine them with `|`.

| Bit | Event |
|-----|-------|
| `IN_ACCESS` | File accessed (read or execute) |
| `IN_ATTRIB` | Metadata changed (permissions, etc.) |
| `IN_CLOSE_WRITE` | File that was open for writing was closed |
| `IN_CLOSE_NOWRITE` | File that was not open for writing was closed |
| `IN_CREATE` | File or directory created **in** the watched directory |
| `IN_DELETE` | File or directory deleted **from** the watched directory |
| `IN_DELETE_SELF` | The watched file or directory **itself** was deleted |
| `IN_MODIFY` | File modified (written) |
| `IN_OPEN` | File opened |
| `IN_ALL_EVENTS` | All of the above, and a few more |

### What `read` gives you

```c
struct inotify_event {
    int      wd;       /* which watch this event is for */
    uint32_t mask;     /* what happened */
    uint32_t cookie;   /* links the two halves of a rename */
    uint32_t len;      /* size of name[] */
    char     name[];   /* optional null-terminated file name */
};
```

- Each event takes **`sizeof( struct inotify_event ) + len`** bytes, so events are **different sizes**.
- **How big a buffer?** You can't know in advance. Either make it **big**, at least room for one event plus the longest filename plus 1 (the read **fails** if the buffer is too small), or ask with `ioctl( fd, FIONREAD, &numbytes )`.
- One `read` can return **several** events back to back if the buffer is big enough. Step through them using each event's size.
- A **rename** in a watched directory shows up as **two** events sharing the same `cookie`.

### Example: wait for a lock file to disappear

This builds on the Lecture 24 lock file. Instead of busy-waiting, block until the lock file is deleted.

```c
const char filename[] = "file.lock";

int main( int argc, char **argv ) {
    bool our_turn = false;
    while ( !our_turn ) {
        int lockFD = open( filename, O_CREAT | O_EXCL | O_WRONLY, 0644 );
        if ( lockFD == -1 ) {
            printf( "The lock file exists and process %d will wait its turn...\n", getpid() );
            int notifyFD = inotify_init( );
            int watched = inotify_add_watch( notifyFD, filename, IN_DELETE_SELF );

            int buffer_size = sizeof( struct inotify_event ) + strlen( filename ) + 1;
            char *event_buffer = malloc( buffer_size );
            read( notifyFD, event_buffer, buffer_size );     /* blocks until the event */
            printf( "Event occurred!\n" );

            free( event_buffer );
            inotify_rm_watch( notifyFD, watched );
            close( notifyFD );
            /* loop around and try to create the lock file again */
        } else {
            char pid[32] = { 0 };
            int bytes_of_pid = sprintf( pid, "%d", getpid() );
            write( lockFD, pid, bytes_of_pid );                /* record who holds the lock */
            close( lockFD );
            our_turn = true;
        }
    }
    printf( "Process %d is in the area protected by file lock.\n", getpid() );
    remove( filename );                                        /* unlock */
    return 0;
}
```

## 3. Consistency: Journalling

A crash or power failure in the middle of an update can leave the file system's own data structures (directories, pointers, inodes) **inconsistent**. For example, a file says it's 12 blocks but its linked list only has 5.

- **Fix it afterwards:** scan the whole disk at boot with `fsck` (UNIX) or `chkdsk` (Windows). It's very slow, and how well it repairs things depends on the damage.
- **Prevent it:** use **transactions**. Each change happens completely or not at all.

### ZFS (Sun/Oracle)

- **Never overwrites blocks in place.** A transaction writes all new data **and metadata** to **new** blocks. Only when it's complete are the references switched from the old blocks to the new ones. Then the old blocks are freed.
- The state on disk is **always consistent**.
- **Weakness:** if the disk is completely full, you **can't even delete** anything, because deleting needs new blocks to write to.

### APFS (Apple)

- **Snapshots:** freeze the file system's state. Later changes are stored as **diffs** against it, so only new data takes space. This makes backups faster, and you can replay changes to get back to a consistent state.
- Copying a file on the same volume doesn't copy the data; both names **point to the same blocks**. That saves space, but it's bad for the "backup by copying to another folder" habit: if those blocks are damaged, **every copy is lost**.
- It uses a "novel copy-on-write metadata scheme", which is similar to ZFS but deliberately vague.

### NTFS (Windows)

Volume layout: **Master File Table (MFT)**, then system files:
- **MFT2**: a mirror of the first rows of the MFT
- **Log file**: the journal
- **Cluster bitmap**: which clusters are in use
- **Attribute definition table**

It uses **journalling**, but only guarantees the **metadata** stays consistent. **User data can still be lost.** That's a deliberate trade-off to keep recovery simpler and faster.

How it works:
1. Metadata changes are written **sequentially to the log**. As soon as they're logged, **control returns to the program**.
2. The logged changes are carried out **in the background**, with a pointer tracking which have been done. A finished transaction is removed from the log.
3. **After a crash:**
   - No transactions in the log: nothing was in progress, so nothing to do.
   - Committed but unfinished: **carry them out**.
   - Aborted: **walk backwards** through the log and **undo** the completed steps.
4. Bonus: writes can be **reordered** for better disk performance.

The order of steps is what makes it safe:
1. Record the change in the **log** (in cache).
2. Modify the **volume** (in cache).
3. **Flush the log** to disk.
4. **Only then** flush the volume changes.

The program asks for a write and **doesn't wait for it to happen**. Can our own programs do that? Yes. That's **asynchronous I/O**, next lecture.

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `inotify_init` | `<sys/inotify.h>` | `int inotify_init( void )` | Create an inotify instance. Returns an fd. |
| `inotify_add_watch` | `<sys/inotify.h>` | `int inotify_add_watch( int fd, const char *path, uint32_t mask )` | Watch `path` for the events in `mask`. Returns a watch descriptor. |
| `inotify_rm_watch` | `<sys/inotify.h>` | `int inotify_rm_watch( int fd, int wd )` | Stop watching. |
| `ioctl` (with `FIONREAD`) | `<sys/ioctl.h>` | `int ioctl( int fd, FIONREAD, int *numbytes )` | How many bytes of events are ready to read. |

Type: `struct inotify_event`. Use the normal `read` and `close` on the inotify fd.

## Exercises

1. [ex1_inotify_watch.c](ex1_inotify_watch.c): watch a directory and report files being created, modified and deleted.
2. [ex2_wait_for_lock.c](ex2_wait_for_lock.c): wait for a lock file to be deleted instead of busy-waiting.
