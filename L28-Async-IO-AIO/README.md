# Lecture 28 — Asynchronous I/O with AIO

Slides: [slides.pdf](slides.pdf)

`O_NONBLOCK` doesn't help with regular files (Lecture 26). The **POSIX Asynchronous I/O interface (AIO)** does:
1. Describe the operation you want in a **control block** (`struct aiocb`).
2. **Enqueue** it: the OS starts it, and your call returns immediately.
3. Find out when it's done, either by **checking** periodically or **blocking** until it finishes, or by having a **callback** run when it completes.

Include `<aio.h>` and **compile with `-lrt`**.

## 1. The Control Block

```c
struct aiocb {
    int             aio_fildes;      /* file descriptor */
    off_t           aio_offset;      /* where in the file to start */
    volatile void  *aio_buf;         /* source (write) or destination (read) */
    size_t          aio_nbytes;      /* how many bytes */
    int             aio_reqprio;     /* priority hint (ignore it) */
    struct sigevent aio_sigevent;    /* what to do when it completes */
    int             aio_lio_opcode;  /* for lio_listio (below) */
};
```

- **`memset` it to 0 first**, then fill in the fields you need.
- `aio_offset` is ignored if the file was opened with `O_APPEND`.
- AIO keeps its **own** file position, separate from regular `read`/`write`. **Don't mix them** on the same file.
- `aio_reqprio` is only a suggestion; the OS can ignore it. We won't use it.

### Being notified: `struct sigevent`

```c
struct sigevent {
    int             sigev_notify;                          /* how to notify */
    int             sigev_signo;                           /* signal number */
    union sigval    sigev_value;                           /* argument for the notification */
    void          (*sigev_notify_function)( union sigval ); /* function to run */
    pthread_attr_t *sigev_notify_attributes;               /* thread attributes */
};

union sigval {          /* holds ONE of these at a time */
    int   sival_int;
    void *sival_ptr;
};
```

A **union** is declared like a struct, but holds only **one** of its fields at a time.

| `sigev_notify` | When the I/O completes |
|----------------|------------------------|
| `SIGEV_NONE` | Nothing happens |
| `SIGEV_SIGNAL` | The signal `sigev_signo` is sent |
| `SIGEV_THREAD` | `sigev_notify_function( sigev_value )` runs in a **new, detached thread**. This is the flexible, convenient one. |

The notify function's signature is **not** a pthread start function: it **returns `void`** and takes a **`union sigval`**, not a `void *`.

## 2. Starting and Checking Operations

```c
int     aio_read( struct aiocb *aiocb );
int     aio_write( struct aiocb *aiocb );
int     aio_error( const struct aiocb *aiocb );
ssize_t aio_return( const struct aiocb *aiocb );
```

- `aio_read`/`aio_write` **enqueue** the request. Their return value says whether **queuing** worked; it is **not** the result of the I/O.
- **Don't touch the control block or the buffer** while the operation is in progress.
- **`aio_error`** should really be called `aio_status`:

| Returns | Meaning |
|---------|---------|
| `0` | Completed **successfully** |
| `EINPROGRESS` | Still waiting or running |
| `-1` | The `aio_error` call itself failed; check `errno` |
| anything else | The operation failed with that error code |

- **`aio_return`** gives the **real result** of the read or write, such as the number of bytes read.
  - Only call it **after** the operation has finished. Before that, the result is undefined.
  - Call it **exactly once** per operation. It frees internal structures, so call it even if you don't need the value.

## 3. Example: Read the Next File While Processing This One

Process a list of files. While processing file *n*, the read of file *n + 1* is already under way. There are two buffers that swap roles each time. The first file has to be read normally, with a blocking read. Error checking is left out to keep it short.

```c
int main( int argc, char **argv ) {
    char *buffer1 = malloc( MAX_SIZE );
    char *buffer2 = malloc( MAX_SIZE );

    int fd = open( argv[1], O_RDONLY );
    memset( buffer1, 0, MAX_SIZE );
    read( fd, buffer1, MAX_SIZE );                  /* first file: blocking read */
    close( fd );

    for ( int i = 2; i < argc; i++ ) {
        int nextFD = open( argv[i], O_RDONLY );
        struct aiocb cb;
        memset( &cb, 0, sizeof( struct aiocb ) );
        cb.aio_nbytes = MAX_SIZE;
        cb.aio_fildes = nextFD;
        cb.aio_offset = 0;
        memset( buffer2, 0, MAX_SIZE );
        cb.aio_buf = buffer2;

        aio_read( &cb );                            /* start reading the NEXT file */
        process( buffer1 );                         /* ...while processing this one */

        while ( aio_error( &cb ) == EINPROGRESS ) {
            sleep( 1 );
        }
        aio_return( &cb );                          /* frees internal structures */
        close( nextFD );

        char *tmp = buffer1;                        /* swap buffers */
        buffer1 = buffer2;
        buffer2 = tmp;
    }
    process( buffer1 );
    free( buffer1 );
    free( buffer2 );
    return 0;
}
```

### Better than `sleep`: `aio_suspend`

```c
int aio_suspend( const struct aiocb *const list[], int nent, const struct timespec *timeout );
```

This **blocks** until **at least one** request in the list has finished, or until the timeout passes. It returns 0 if something finished and -1 on timeout. If something has already finished, it returns immediately.

## 4. Callback When Complete

```c
void worker( union sigval argument ) {
    char *buffer = (char *) argument.sival_ptr;
    printf( "Worker thread here. Buffer contains: %s\n", buffer );
    free( buffer );
}

int main( int argc, char **argv ) {
    char *buffer = malloc( MAX_SIZE );
    int fd = open( "example.txt", O_RDONLY );
    memset( buffer, 0, MAX_SIZE );

    struct aiocb cb;
    memset( &cb, 0, sizeof( struct aiocb ) );
    cb.aio_nbytes = MAX_SIZE;
    cb.aio_fildes = fd;
    cb.aio_offset = 0;
    cb.aio_buf = buffer;
    cb.aio_sigevent.sigev_notify = SIGEV_THREAD;
    cb.aio_sigevent.sigev_notify_function = worker;
    cb.aio_sigevent.sigev_value.sival_ptr = buffer;    /* worker's argument */

    aio_read( &cb );
    pthread_exit( NULL );     /* end main, but let other threads (the callback) finish */
}
```

## 5. Cancelling

```c
int aio_cancel( int fd, struct aiocb *aiocb );   /* aiocb = NULL: everything outstanding on fd */
```

It only **tries** to cancel. It returns one of:

| Returns | Meaning |
|---------|---------|
| `AIO_CANCELED` | Cancelled. (The slides spell it `AIO_CANCELLED`, but the real constant has one L.) |
| `AIO_NOTCANCELED` | At least one couldn't be cancelled |
| `AIO_ALLDONE` | Already finished before it could be cancelled |
| `-1` | Error; check `errno` |

## 6. A List of Requests: `lio_listio`

```c
int lio_listio( int mode, struct aiocb *const list[], int nent, struct sigevent *sigev );
```

- Submit **many requests at once**. Set each control block's `aio_lio_opcode` to `LIO_READ`, `LIO_WRITE` or `LIO_NOP`.
- `mode = LIO_WAIT`: don't return until **all** are done. `sigev` is ignored.
- `mode = LIO_NOWAIT`: return once they're **queued**. `sigev`, if not `NULL`, fires once when **all** are complete. Each block's own notification can still fire too.

## 7. AIO Is Hard

On Linux, glibc's POSIX AIO is actually implemented with **threads doing blocking reads**. It works, and it's the portable POSIX way, but it **doesn't scale** to huge numbers of requests. For that, look at **libevent** (next lecture).

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `aio_read` | `<aio.h>` | `int aio_read( struct aiocb *cb )` | Enqueue an asynchronous read. |
| `aio_write` | `<aio.h>` | `int aio_write( struct aiocb *cb )` | Enqueue an asynchronous write. |
| `aio_error` | `<aio.h>` | `int aio_error( const struct aiocb *cb )` | Status: 0 done, `EINPROGRESS`, or an error code. |
| `aio_return` | `<aio.h>` | `ssize_t aio_return( const struct aiocb *cb )` | The finished operation's result. Call it once, after it's done. |
| `aio_suspend` | `<aio.h>` | `int aio_suspend( const struct aiocb *const list[], int n, const struct timespec *timeout )` | Block until one of the requests finishes, or the timeout passes. |
| `aio_cancel` | `<aio.h>` | `int aio_cancel( int fd, struct aiocb *cb )` | Try to cancel a request (or all requests on `fd`). |
| `lio_listio` | `<aio.h>` | `int lio_listio( int mode, struct aiocb *const list[], int n, struct sigevent *sev )` | Submit a list of requests at once. |

Types: `struct aiocb`, `struct sigevent`, `union sigval`. **Link with `-lrt`.**

## Exercises

1. [ex1_aio_read.c](ex1_aio_read.c): start an asynchronous read, keep doing other work until it finishes, then collect the result.
2. [ex2_aio_callback.c](ex2_aio_callback.c): read two files at once and have a callback thread report each one as it completes.
