# Pollinator
A light abstraction over Linux's epoll event system to facilitate building C applications with asynchronous, non-blocking IO.

## Usage
First, include the header and create a new poller:

```c
#include "poller.h"

Poller poller = poller_new();
```

Now take the file descriptor you wish to monitor (an open file, a socket, a pipe, etc) and register it into the poller. This will give you a _poller entry_ which you can later use to manipulate it (e.g., change the entry's interests):

```c
int fd = ...; // Your file descriptor

// Define the interests, or events you want to be notified about on this fd
PollerInterests interests = POLLER_INTEREST_READ | POLLER_INTEREST_WRITE;

// Specify opaque user data, this value will be passed onto your callback handlers
void* user_data = NULL;

// Specify your event handlers as function pointers (or null to ignore calling)
PollerEntryHandlers handlers = {
    .on_readable = &my_read_handler, // Called when the fd can be read from
    .on_writeable = &my_write_handler, // Called when the fd can be written to
    .on_freeing = &my_free_handler // Called when freeing the entry
};

// Register the entry in the poller.
PollerEntry entry = poller_register_fd(poller, fd, interests, user_data, handlers);
```

The callback handlers are function pointers that all share the same signature:

```c
typedef void (*PollerEntryCallback)(PollerEntry entry, int fd, void* data);
```

The `data` is an opaque value (ignored by the poller) that allows passing state to your callback handlers. Here you can put whatever data structure you need. If you're building a server handling client connections for example, you'll allocate a struct with the client's information and a buffer to hold bytes read. Make sure to free these data structures on your freeing handler!

Now to wait for events, you make a simple event loop:

```c
while (1) {
    int nfds = poller_wait(poller, -1);
    printf("%d event%s!\n", nfds, nfds == 1 ? "" : "s");
}
```

You may update an existing entry's interests with `poller_set_entry_interests`, or once a file descriptor is closed you may un-register it from the poller with `poller_unregister` (note: the unregister method does NOT close the file descriptor).
