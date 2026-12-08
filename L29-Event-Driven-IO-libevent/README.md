# Lecture 29 — Event-Driven I/O with libevent

Slides: [slides.pdf](slides.pdf)

`select`/`poll`, cURL multi and POSIX AIO each have drawbacks. **libevent** is a library built for high-performance, scalable network servers. The way of thinking changes: instead of asking "will this call block?", think of I/O as **events**. **When something happens, run a callback.**

> **Setup (WSL):** `sudo apt install libevent-dev`. Compile with **`-levent`** (and `-pthread` if you use threads).

## 1. Getting Ready

libevent has many configuration options, mostly too advanced for this course: custom fatal-error handling, custom memory allocation, and so on. The one that matters is telling it to use pthreads:

```c
#include <event2/thread.h>
int evthread_use_pthreads( void );    /* 0 on success, -1 on failure; link with -levent_pthreads */
```

It sets up all the locking, condition-variable and thread pieces in one go.

## 2. The Event Base

Every event belongs to an **`event_base`**: a container for a set of events, plus some configuration.
- If locking is enabled, the base is safe to use from several threads, but **only one thread can run its loop**. For multiple threads, use multiple bases.
- The base uses a **backend** to check which events are ready: `select`, `poll`, `epoll`, `kqueue`, `devpoll`, `evport`, `win32`… **You don't need to care which one.** That's the point of libevent.

```c
struct event_base *event_base_new( void );                                       /* default settings */
struct event_base *event_base_new_with_config( const struct event_config *cfg ); /* custom settings */
struct event_config *event_config_new( void );
void event_config_free( struct event_config *cfg );
void event_base_free( struct event_base *base );
```

Default settings are fine for this course.

### What's available?

```c
const char **methods = event_get_supported_methods();
printf( "Starting Libevent %s. Available methods are:\n", event_get_version() );
for ( int i = 0; methods[i] != NULL; ++i ) {
    printf( "    %s\n", methods[i] );           /* e.g. epoll, poll, select */
}
```

```c
struct event_base *base = event_base_new();
if ( !base ) {
    puts( "Couldn't get an event_base!" );
} else {
    printf( "Using Libevent with backend method %s.", event_base_get_method( base ) );
    enum event_method_feature f = event_base_get_features( base );
    if ( f & EV_FEATURE_ET )  printf( " Edge-triggered events are supported." );
    if ( f & EV_FEATURE_O1 )  printf( " O(1) event notification is supported." );
    if ( f & EV_FEATURE_FDS ) printf( " All FD types are supported." );
    puts( "" );
}
```

On Linux this usually reports **epoll**. You don't need to learn epoll; libevent hides it.

## 3. Events

Like everything else in this unit, an event happens **on a file descriptor**.

**Life cycle of an event:**
1. **Created**, and **initialized** once it's tied to a base.
2. **Added**: now it's **pending**, waiting for its condition.
3. The condition happens while it's pending: your **callback runs** (the event is **active**).
4. **Deleted**: it's no longer pending. It can be added again later.

```c
typedef void (*event_callback_fn)( evutil_socket_t fd, short what, void *arg );

struct event *event_new( struct event_base *base, evutil_socket_t fd, short what,
                         event_callback_fn cb, void *arg );
void event_free( struct event *ev );       /* fine even if pending or active */

int event_add( struct event *ev, const struct timeval *tv );   /* tv = timeout, or NULL for none */
int event_del( struct event *ev );
```

- `evutil_socket_t` is just an `int` on Linux. Pass your normal fd.
- `arg` is passed to your callback, like the `void *` argument to a thread.
- To pass **the event itself** as `arg`, use `event_self_cbarg()`. Normally you couldn't, because the event doesn't exist yet when you call `event_new`.

### `what` flags (combine with `|`)

| Flag | Meaning |
|------|---------|
| `EV_TIMEOUT` | Ignored when you ask for events, but shows up in the callback's `what` if the **timeout** passed in `event_add` fired |
| `EV_READ` | fd is ready to read |
| `EV_WRITE` | fd is ready to write |
| `EV_SIGNAL` | A signal arrived |
| `EV_PERSIST` | Stay **pending** after firing, so it can fire again. Without it, the event fires **once**. |
| `EV_ET` | **Edge-triggered**: report a *change* in readiness, not ongoing readiness |

## 4. Dispatching: The Event Loop

Nothing happens until you **run the loop**:

```c
int event_base_dispatch( struct event_base *base );          /* = event_base_loop( base, 0 ) */
int event_base_loop( struct event_base *base, int flags );
```

| Flag | Meaning |
|------|---------|
| `EVLOOP_ONCE` | Wait for some events to become active, run them all, then return |
| `EVLOOP_NONBLOCK` | Don't wait: run whatever is ready right now, then return |
| `EVLOOP_NO_EXIT_ON_EMPTY` | Keep looping even when no events are pending (normally the loop exits then) |

Stopping the loop yourself, usually from inside a callback:

```c
int event_base_loopexit( struct event_base *base, const struct timeval *tv );  /* stop after tv (NULL = now); finish active events first */
int event_base_loopbreak( struct event_base *base );                           /* stop right after the current callback */
```

### Example

```c
void cb_func( evutil_socket_t fd, short what, void *arg ) {
    const char *data = arg;
    printf( "Got an event on socket %d:%s%s%s%s [%s]",
            (int) fd,
            ( what & EV_TIMEOUT ) ? " timeout" : "",
            ( what & EV_READ )    ? " read"    : "",
            ( what & EV_WRITE )   ? " write"   : "",
            ( what & EV_SIGNAL )  ? " signal"  : "",
            data );
}

void main_loop( evutil_socket_t fd1, evutil_socket_t fd2 ) {
    struct timeval five_seconds = { 5, 0 };
    struct event_base *base = event_base_new();
    /* fd1 and fd2 already set up and made non-blocking */
    struct event *ev1 = event_new( base, fd1, EV_TIMEOUT | EV_READ | EV_PERSIST, cb_func, (char *) "Reading event" );
    struct event *ev2 = event_new( base, fd2, EV_WRITE | EV_PERSIST, cb_func, (char *) "Writing event" );
    event_add( ev1, &five_seconds );     /* read, or time out every 5 s */
    event_add( ev2, NULL );              /* no timeout */
    event_base_dispatch( base );
}
```

### Global cleanup

```c
void libevent_global_shutdown( void );
```

Call this **last**, after everything else from libevent is freed. It cleans up libevent's internal globals, not the things you created; free those yourself first.

## 5. Bufferevents

You don't want a callback for every single byte that arrives. **Bufferevents** fire when **enough data** has been read or written. They're for **TCP sockets** (files are always "ready" anyway).

- Each bufferevent has an **input buffer** and an **output buffer**, a **read callback** and a **write callback**, plus an **event callback** for connects, errors and end-of-file.
- By default the read callback fires whenever **any** data arrives, and the write callback fires when the output buffer is **emptied**.

**Watermarks:**

| Watermark | Effect | Default |
|-----------|--------|---------|
| Read low | Read callback fires once the input buffer is at least this full | 0 (every chunk) |
| Read high | Stop reading from the socket once the buffer is this full, until some is taken out | unlimited |
| Write low | Write callback fires when the output buffer drains to this level | 0 (when empty) |
| Write high | Special uses only; doesn't do what you'd expect | |

```c
#include <event2/bufferevent.h>

struct bufferevent *bufferevent_socket_new( struct event_base *base, evutil_socket_t fd,
                                            enum bufferevent_options options );
void bufferevent_free( struct bufferevent *bev );

typedef void (*bufferevent_data_cb)( struct bufferevent *bev, void *ctx );
typedef void (*bufferevent_event_cb)( struct bufferevent *bev, short events, void *ctx );

void bufferevent_setcb( struct bufferevent *bufev, bufferevent_data_cb readcb, bufferevent_data_cb writecb,
                        bufferevent_event_cb eventcb, void *cbarg );       /* NULL = no callback */
int bufferevent_socket_connect( struct bufferevent *bev, struct sockaddr *address, int addrlen );
```

- Options: **`BEV_OPT_CLOSE_ON_FREE`** (close the socket when the bufferevent is freed) and **`BEV_OPT_THREADSAFE`** (use locks so several threads can use it).
- `cbarg` is **shared** by all three callbacks.
- Pass **`fd = -1`** to `bufferevent_socket_new` when the socket doesn't exist yet. `bufferevent_socket_connect` will create it.

```c
void eventcb( struct bufferevent *bev, short events, void *ptr ) {
    if ( events & BEV_EVENT_CONNECTED ) {
        /* connected to 127.0.0.1:8080: start reading or writing */
    } else if ( events & BEV_EVENT_ERROR ) {
        /* error while connecting */
    }
}

int main_loop( ) {
    struct event_base *base = event_base_new();
    struct sockaddr_in sin;
    memset( &sin, 0, sizeof( sin ) );
    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = htonl( 0x7f000001 );   /* 127.0.0.1 */
    sin.sin_port = htons( 8080 );

    struct bufferevent *bev = bufferevent_socket_new( base, -1, BEV_OPT_CLOSE_ON_FREE );
    bufferevent_setcb( bev, NULL, NULL, eventcb, NULL );
    if ( bufferevent_socket_connect( bev, (struct sockaddr *) &sin, sizeof( sin ) ) < 0 ) {
        bufferevent_free( bev );
        return -1;
    }
    event_base_dispatch( base );
    return 0;
}
```

---

## New Functions Introduced

| Function | Header | Signature | Purpose |
|----------|--------|-----------|---------|
| `evthread_use_pthreads` | `<event2/thread.h>` | `int evthread_use_pthreads( void )` | Make libevent thread-aware. |
| `event_base_new` | `<event2/event.h>` | `struct event_base *event_base_new( void )` | Create an event base. |
| `event_base_free` | `<event2/event.h>` | `void event_base_free( struct event_base *base )` | Free it. |
| `event_get_supported_methods` | `<event2/event.h>` | `const char **event_get_supported_methods( void )` | NULL-terminated list of available backends. |
| `event_get_version` | `<event2/event.h>` | `const char *event_get_version( void )` | libevent version string. |
| `event_base_get_method` | `<event2/event.h>` | `const char *event_base_get_method( const struct event_base *base )` | Which backend this base uses. |
| `event_new` | `<event2/event.h>` | `struct event *event_new( struct event_base *b, evutil_socket_t fd, short what, event_callback_fn cb, void *arg )` | Create an event on `fd`. |
| `event_free` | `<event2/event.h>` | `void event_free( struct event *ev )` | Free an event, even if pending. |
| `event_add` | `<event2/event.h>` | `int event_add( struct event *ev, const struct timeval *tv )` | Make it pending, with an optional timeout. |
| `event_del` | `<event2/event.h>` | `int event_del( struct event *ev )` | Make it non-pending. |
| `event_base_dispatch` | `<event2/event.h>` | `int event_base_dispatch( struct event_base *base )` | Run the event loop. |
| `event_base_loop` | `<event2/event.h>` | `int event_base_loop( struct event_base *base, int flags )` | Run the loop with flags. |
| `event_base_loopexit` | `<event2/event.h>` | `int event_base_loopexit( struct event_base *base, const struct timeval *tv )` | Stop the loop after `tv`. |
| `event_base_loopbreak` | `<event2/event.h>` | `int event_base_loopbreak( struct event_base *base )` | Stop right after the current callback. |
| `libevent_global_shutdown` | `<event2/event.h>` | `void libevent_global_shutdown( void )` | Final global cleanup. Call it last. |
| `bufferevent_socket_new` | `<event2/bufferevent.h>` | see above | Buffered events on a TCP socket. |
| `bufferevent_setcb` | `<event2/bufferevent.h>` | see above | Set the read, write and event callbacks. |
| `bufferevent_socket_connect` | `<event2/bufferevent.h>` | see above | Connect, creating the socket if needed. |
| `bufferevent_free` | `<event2/bufferevent.h>` | `void bufferevent_free( struct bufferevent *bev )` | Free a bufferevent. |

## Exercises

1. [ex1_stdin_events.c](ex1_stdin_events.c): react to lines typed on the keyboard, and to timeouts, with one event and a callback.
2. [ex2_event_server.c](ex2_event_server.c): rewrite Lecture 26's two-port `select` server with libevent.
