# Lecture 24 — Concurrency in File Systems

Slides: [slides.pdf](slides.pdf)

To understand locking files, it helps to peek under the file system interface at how files are laid out on disk. Then we look at **record locking** (locking part of a file with `fcntl`), the simpler `lockf`, and using **a file itself as a lock**.

## 1. How Files Are Stored on Disk

| Strategy | How | Problem |
|----------|-----|---------|
| **Contiguous** | A file of *n* blocks starting at block *b* uses *b, b+1, …, b+n−1*. | Big files are hard to place, and how much space do you leave for a file to grow? |
| **Linked** | Each block points to the next. The directory stores head and tail. | Reaching block *i* means following *i* pointers. |
| **Indexed** | All the pointers go in one **index block**. Block *i* is at index *i*. Pointers start as null and are filled in as blocks are added. | The index block itself has a fixed size. |

Ways to handle bigger files with indexed allocation:
1. **Linked scheme:** chain index blocks together. The last entry points to the next index block.
2. **Multilevel index:** the first-level block points to second-level blocks, which point to data. With 4 KB blocks and 4-byte pointers, that's 1024 pointers per block, so two levels allow files up to **4 GB**.
3. **Combined scheme (UNIX):** the **inode** holds 15 pointers.
   - The first **12** point **directly** to data blocks.
   - The **13th** points to a single indirect block.
   - The **14th** points to a double indirect block.
   - The **15th** points to a triple indirect block.

The **inode** is just a data structure stored on disk. When you lock a file, you're really locking its inode.

## 2. Record Locking with `fcntl`

`flock()` (Lecture 3) locks the **whole** file. `fcntl` can lock a **byte range**, which is called **record locking**. More concurrency: one process can write the start of a file while another writes the end.

```c
#include <fcntl.h>
int fcntl( int fd, int command, ... /* struct flock *flockptr */ );
```

`fcntl` does many things, so the third argument is only used for some commands.

```c
struct flock {
    short l_type;    /* F_RDLCK, F_WRLCK, or F_UNLCK */
    short l_whence;  /* SEEK_SET, SEEK_CUR, or SEEK_END */
    off_t l_start;   /* offset in bytes, relative to l_whence */
    off_t l_len;     /* length in bytes; 0 means "to end of file", including anything appended later */
    pid_t l_pid;     /* filled in by F_GETLK */
};
```

- **Read locks** are compatible with other read locks. A **write lock** is compatible with nothing. It's like readers-writers.
- **Unlocking** is also a set-lock, with `l_type = F_UNLCK`. You can unlock part of a region; the system splits and merges locks as needed.
- `l_whence` works like `fseek`: `SEEK_SET` (from the start), `SEEK_CUR` (from the current position), `SEEK_END` (from the end).
- A lock may extend **past the end of the file**, which is handy for appending.
- It **can deadlock**: process 1 locks file 1 and wants file 2, while process 2 has file 2 and wants file 1.

| Command | Behaviour |
|---------|-----------|
| `F_GETLK` | Would this lock be blocked? If so, `*flockptr` is **overwritten** with the blocking lock, including `l_pid`. If not, `l_type` is set to `F_UNLCK`. |
| `F_SETLK` | Set or clear the lock. If it can't, return **-1** and set `errno`. This is **trylock** behaviour, useful for avoiding deadlock. |
| `F_SETLKW` | Same, but **blocks** until the lock is available ("W" = wait). |

### Lock and unlock a whole file

```c
int write_lock_file( int fd ) {
    struct flock fl;
    fl.l_type = F_WRLCK;
    fl.l_start = 0;
    fl.l_whence = SEEK_SET;
    fl.l_len = 0;                 /* whole file */
    return fcntl( fd, F_SETLK, &fl );
}

int unlock_file( int fd ) {
    struct flock fl;
    fl.l_type = F_UNLCK;
    fl.l_start = 0;
    fl.l_whence = SEEK_SET;
    fl.l_len = 0;
    return fcntl( fd, F_SETLK, &fl );
}
```

### Check whether a range is locked

```c
int fd = open( "example.txt", O_RDONLY );
struct flock lock;
lock.l_type = F_RDLCK;
lock.l_start = 1024;
lock.l_whence = SEEK_SET;
lock.l_len = 256;
fcntl( fd, F_GETLK, &lock );
if ( lock.l_type == F_UNLCK ) {
    /* nobody would block us */
} else if ( lock.l_type == F_WRLCK ) {
    printf( "File locked by process ID %d.\n", lock.l_pid );
    return -1;
}
```

**`F_GETLK` is for information only.** "Check, then lock" isn't atomic, because someone could grab the lock in between. To actually get the lock, call `F_SETLK` and check for -1, or `F_SETLKW` to wait.

`fcntl` **changes** fields in your `struct flock`, so reset them before reusing it.

## 3. `lockf`: The Simple Version

```c
int lockf( int fd, int command, off_t length );
```

| Command | Meaning |
|---------|---------|
| `F_LOCK` | Exclusive lock (blocks) |
| `F_TLOCK` | Try to get an exclusive lock (trylock) |
| `F_ULOCK` | Unlock |
| `F_TEST` | 0 if unlocked, -1 if locked |

- The section starts at the **current file position** and runs for `length` bytes. A length of 0 means the rest of the file.
- Closing the fd **automatically unlocks**.
- On some systems `lockf` is built on `fcntl`; on others it isn't. **Don't mix them.** Unlock with the same function you locked with.

**Both `fcntl` and `lockf` locks are advisory.** Like a mutex, they only work if everyone follows the protocol. **Mandatory** locks exist, but they're hard to use and the kernel docs recommend against them.

## 4. Using a File as a Lock

The **existence** of a file can be the lock. For example, git creates `index.lock` so two git commands don't modify the same repository at once: file present means locked, file absent means unlocked.

Naively "check if it exists, then create it" has a race: two processes can both see it missing and both create it. Use flags that make creation **atomic**:

| Flag | Meaning |
|------|---------|
| `O_RDONLY` / `O_WRONLY` / `O_RDWR` | Read, write, or both |
| `O_APPEND` | Write at the end |
| `O_TRUNC` | Empty the file first |
| `O_CREAT` | Create the file if needed |
| `O_EXCL` | With `O_CREAT`: **you must be the one to create it**. Fail if it already exists. |

```c
int open( const char *filename, int flags, ... );           /* -1 on error */
int rename( const char *old_filename, const char *new_filename ); /* 0 on success; ATOMIC */
int remove( const char *filename );                         /* 0 on success; ATOMIC */
```

- **Lock:** `open( "x.lock", O_CREAT | O_EXCL | O_WRONLY, 0644 )`. If it fails, someone else holds the lock.
- **Unlock:** `remove( "x.lock" )`.

**Or use `rename`**, which is also atomic: create the lock file once, then
- **lock** by `rename( "file.lock", "file.locked" )`. Only one caller can succeed; the rest get -1.
- **unlock** by renaming it back.

```c
int shared = 0;

void *run( void *arg ) {
    int *id = (int *) arg;
    while ( rename( "file.lock", "file.locked" ) == -1 ) {
        printf( "Thread %d waiting.\n", *id );
    }
    printf( "Thread %d in critical section.\n", *id );
    shared++;
    rename( "file.locked", "file.lock" );     /* unlock */
    free( arg );
    pthread_exit( NULL );
}

int main( int argc, char **argv ) {
    int lock_fd = open( "file.lock", O_CREAT | O_EXCL | O_WRONLY, 0644 );
    if ( lock_fd == -1 ) {
        printf( "File creation failed.\n" );
        return -1;
    }
    /* create and join NUM_THREADS threads running run() ... */
    close( lock_fd );
    remove( "file.lock" );
    return 0;
}
```

This works between **completely separate programs** that share nothing but a file system. Note that the waiting loop **busy-waits**.

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `fcntl` | `<fcntl.h>` | `int fcntl( int fd, int cmd, ... /* struct flock * */ )` | With `F_GETLK` / `F_SETLK` / `F_SETLKW`: test, set (try) or set (wait) a byte-range lock. |
| `lockf` | `<unistd.h>` | `int lockf( int fd, int cmd, off_t len )` | Simple exclusive lock from the current position: `F_LOCK`, `F_TLOCK`, `F_ULOCK`, `F_TEST`. |
| `rename` | `<stdio.h>` | `int rename( const char *old, const char *new )` | Atomically rename a file. Returns 0 on success, -1 on failure. |
| `remove` | `<stdio.h>` | `int remove( const char *path )` | Atomically delete a file or directory. Returns 0 on success. |

Type: `struct flock`. Flag: `O_EXCL` (with `O_CREAT`).

## Exercises

1. [ex1_record_lock.c](ex1_record_lock.c): lock one record of a shared file with `fcntl`, and see who's blocking you.
2. [ex2_lock_file.c](ex2_lock_file.c): protect a shared counter using a lock file and `rename`.
