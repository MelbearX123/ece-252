# Lecture 26 — Asynchronous I/O with select, poll

Slides: [slides.pdf](slides.pdf)

`read` blocks until the data is there. That's sensible if the very next line needs the data. But you don't stare blankly while waiting for a bus; you use the time. So far our answer has been **threads**: one blocks and the others carry on. Sometimes threads aren't an option:
- race conditions
- per-thread stack overhead
- a limit on the number of threads, as on some embedded systems
- languages like JavaScript that don't let you create threads

**Asynchronous (non-blocking) I/O** is the other tool.

## 1. Non-blocking Sockets

```c
int fd = open( "example.txt", O_RDONLY | O_NONBLOCK );
int bytes_read = read( fd, buffer, num_bytes );   /* "returns instantly"... */
```

For a regular **file**, `O_NONBLOCK` doesn't help. It means "don't wait when **no data is available**", and a file always has data available, even if it's slow to come off the disk.

**Sockets** are different: there may really be nothing to read yet. You can make a socket non-blocking:

```c
sockfd = socket( AF_INET, SOCK_STREAM, 0 );
fcntl( sockfd, F_SETFL, O_NONBLOCK );
```

Now `accept()`, `recv()` and `recvfrom()` never block. If there's nothing there, they return **-1** with `errno` set to **`EAGAIN` or `EWOULDBLOCK`**. The spec doesn't say which, so **check both**.

But a server listening on several sockets that just loops calling `accept()` on each one is **tight polling**, which burns CPU. Blocking on one socket is bad too: what if the next connection comes in on a different one? We need a **third option**.

## 2. `select()`

Watch a **group** of file descriptors and **block until at least one is ready**, or until a timeout.

```c
int select( int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
            struct timeval *timeout );
```

| Parameter | Meaning |
|-----------|---------|
| `nfds` | **Highest fd in any set, plus 1.** The kernel scans fds 0 … nfds−1. |
| `readfds` | fds you want to **read** from (or `accept` on) |
| `writefds` | fds you want to **write** to without blocking (small writes only) |
| `exceptfds` | fds in an **exceptional** state, which usually means TCP out-of-band data (not covered) |
| `timeout` | Maximum wait. `NULL` means wait forever; `{0, 0}` means return immediately. |

You can pass `NULL` for any set you don't need. `select` returns **-1** on error, **0** on timeout, or the **number of ready fds**. A signal can also interrupt it.

An `fd_set` is a **bitfield** that holds up to 1024 fds. Use these macros:

```c
void FD_ZERO( fd_set *set );          /* empty the set: do this first */
void FD_SET( int fd, fd_set *set );   /* add fd */
void FD_CLR( int fd, fd_set *set );   /* remove fd */
int  FD_ISSET( int fd, fd_set *set ); /* after select: is fd ready? */
```

```c
struct timeval {
    long tv_sec;     /* seconds */
    long tv_usec;    /* microseconds */
};
```

**Quirks of select:**
- It **modifies the sets in place**. Afterwards, only the ready fds are still set. **Rebuild the sets before every call.**
- It *may* modify `timeout` (it depends on the system), so **reset it before every call**.
- It doesn't tell you **which** fd is ready. Check **each one** with `FD_ISSET`, because several may be ready at once.

### Example: three services

```c
void listen_for_connections( int service1_sock, int service2_sock, int service3_sock ) {
    int nfds = 1 + max( service1_sock, service2_sock, service3_sock );
    fd_set s;
    struct timeval tv;
    while ( !quit ) {
        FD_ZERO( &s );                       /* rebuild every time */
        FD_SET( service1_sock, &s );
        FD_SET( service2_sock, &s );
        FD_SET( service3_sock, &s );
        tv.tv_sec = 30;                      /* reset every time */
        tv.tv_usec = 0;
        int res = select( nfds, &s, NULL, NULL, &tv );
        if ( res == -1 ) {
            printf( "An error occurred in select(): %s.\n", strerror( errno ) );
            quit = 1;
        } else if ( res == 0 ) {
            printf( "Still waiting; nothing occurred recently.\n" );
        } else {
            if ( FD_ISSET( service1_sock, &s ) ) service1_activate( );
            if ( FD_ISSET( service2_sock, &s ) ) service2_activate( );
            if ( FD_ISSET( service3_sock, &s ) ) service3_activate( );
        }
    }
}
```

If data arrives while an `activate()` is running, the next `select` returns immediately.

### Chat server idea

- `select` on the **listening socket** plus **every connected client**.
- If the **listening socket** is ready: `accept` the new client, add it to the set, and maybe tell everyone "X joined".
- If a **client socket** is ready: read from it.
  - If you got data, forward it to all the other clients.
  - If `read`/`recv` returns **0 or less**, the client **disconnected**. A closed socket also shows up as "ready to read". Remove it from the set, and maybe tell everyone "X left".

When connections come and go, managing the sets gets fiddly, because `select` keeps changing them.

### `pselect`

```c
int pselect( int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
             const struct timespec *timeout, const sigset_t *sigmask );

struct timespec { long tv_sec; long tv_nsec; };   /* nanoseconds; never modified */
```

It also **sets the signal mask atomically** for the duration of the wait. It's the same as doing this, but with no gap where a signal could sneak in:

```c
sigset_t origmask;
pthread_sigmask( SIG_SETMASK, &sigmask, &origmask );
ready = select( nfds, &readfds, &writefds, &exceptfds, timeout );
pthread_sigmask( SIG_SETMASK, &origmask, NULL );
```

`pthread_sigmask` is the POSIX-threads version of `sigprocmask` from Lecture 6.

**A portable nap:** call `select( 0, NULL, NULL, NULL, &tv )` with empty sets. It just sleeps for the timeout, and `select` is in the standard everywhere.

## 3. `poll()`

`poll` does the same job with a simpler interface:

```c
int poll( struct pollfd *fds, nfds_t nfds, int timeout );

struct pollfd {
    int   fd;        /* file descriptor */
    short events;    /* what you want to know about (you set this) */
    short revents;   /* what happened (the kernel sets this) */
};
```

- `nfds` is just the **number of entries** in the array.
- `timeout` is in **milliseconds**. `0` means don't wait; a **negative** value means wait forever.

| `events` you ask for | Meaning |
|----------|---------|
| `POLLIN` | Data ready to read (or a connection to accept) |
| `POLLOUT` | Can write without blocking |
| `POLLPRI` | Exceptional condition (out-of-band data) |

`revents` can also contain:
- `POLLERR`: an error
- `POLLHUP`: the other side hung up
- `POLLNVAL`: invalid fd, for example an uninitialized one

These are bit flags: combine them with `|` and test them with `&`.

```c
struct pollfd pollfds[3];
pollfds[0].fd = service1_sock;  pollfds[0].events = POLLIN;
pollfds[1].fd = service2_sock;  pollfds[1].events = POLLIN;
pollfds[2].fd = service3_sock;  pollfds[2].events = POLLIN;
int timeout = 30 * 1000;
while ( !quit ) {
    int res = poll( pollfds, 3, timeout );
    if ( res == -1 ) {
        printf( "An error occurred in poll(): %s.\n", strerror( errno ) );
        quit = 1;
    } else if ( res == 0 ) {
        printf( "Still waiting; nothing occurred recently.\n" );
    } else {
        if ( pollfds[0].revents & POLLIN ) service1_activate( );
        if ( pollfds[1].revents & POLLIN ) service2_activate( );
        if ( pollfds[2].revents & POLLIN ) service3_activate( );
    }
}
```

**select vs. poll:**
- They do the same job.
- `poll` has **no max-fd calculation**, **no three sets**, and **no rebuilding** each time round the loop.
- **Both are slow at scale.** They're linear in the number of fds, and at around a hundred fds you spend real CPU time working out which one changed. **libevent** (Lecture 29) is the efficient alternative.

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `fcntl` (with `F_SETFL`) | `<fcntl.h>` | `fcntl( sockfd, F_SETFL, O_NONBLOCK )` | Make a socket non-blocking. |
| `select` | `<sys/select.h>` | `int select( int nfds, fd_set *r, fd_set *w, fd_set *e, struct timeval *timeout )` | Block until an fd in the sets is ready, or until the timeout. Modifies the sets. |
| `FD_ZERO` / `FD_SET` / `FD_CLR` / `FD_ISSET` | `<sys/select.h>` | see above | Build and test an `fd_set`. |
| `pselect` | `<sys/select.h>` | `int pselect( int nfds, fd_set *r, fd_set *w, fd_set *e, const struct timespec *t, const sigset_t *mask )` | `select` plus an atomic signal-mask change. |
| `pthread_sigmask` | `<signal.h>` | `int pthread_sigmask( int how, const sigset_t *set, sigset_t *old )` | Thread version of `sigprocmask`. |
| `poll` | `<poll.h>` | `int poll( struct pollfd *fds, nfds_t nfds, int timeout_ms )` | Like `select`, with an array of `struct pollfd`. |

Types: `fd_set`, `struct timeval`, `struct timespec`, `struct pollfd`.

## Exercises

1. [ex1_select_two_ports.c](ex1_select_two_ports.c): one server, two listening ports, no threads, using `select`.
2. [ex2_poll_stdin_socket.c](ex2_poll_stdin_socket.c): use `poll` to wait on the keyboard and a socket at the same time, with a timeout.
