#ifndef _POLLER_H_
#define _POLLER_H_

/**
 * Represents a poller instance.
 *
 * This is a small pointer type, copies will point to the same poller instance.
 */
typedef struct PollerInternal* Poller;

/**
 * Represents a file descriptor entry in a poller instance.
 *
 * This is a small pointer type, copies will point to the same poller entry instance.
 */
typedef struct PollerEntryInternal* PollerEntry;

/**
 * Represents a callback on a poller entry that can handle events such as reading, writing, or
 * freeing.
 * 
 * @param entry The entry that had an event.
 * @param data The data associated with the entry.
 */
typedef void (*PollerEntryCallback)(PollerEntry entry, int fd, void* data);

/**
 * Represents the callbacks for a poller fd entry. Setting a callback to `NULL`effectively disables
 * it.
 */
typedef struct PollerEntryHandlers {
    PollerEntryCallback on_readable;
    PollerEntryCallback on_writeable;
    PollerEntryCallback on_freeing;
} PollerEntryHandlers;

/**
 * Enumerates the events of interest in a poller fd entry.
 */
typedef enum {
    POLLER_INTEREST_NOOP = 0,
    POLLER_INTEREST_READ = 0x001,
    POLLER_INTEREST_WRITE = 0x004,
    POLLER_INTEREST_READWRITE = POLLER_INTEREST_READ | POLLER_INTEREST_WRITE,
} PollerInterests;

/**
 * Creates a new poller instance and returns it.
 *
 * If any error occurs, `NULL` is returned and `errno` is set.
 */
Poller poller_new();

/**
 * Frees all resources used by the given poller instance.
 *
 * All remaining entries from this poller are freed too and should no longer be used. The freeing
 * callback for each entry will be called, but their file descriptors will not be automatically
 * closed (if you wish to close them, you must do so manually, for example in the callback).
 *
 * Does nothing when the poller is `NULL`.
 *
 * @param poller The poller instance.
 */
void poller_free(Poller poller);

/**
 * Registers a file descriptor in this poller with the given interests.
 *
 * @param poller The poller instance.
 * @param fd The file descriptor to register.
 * @param interests The events of interest for this poller entry.
 * @param data An opaque value to be passed to the event callbacks.
 * @param handlers The event handlers for the fd entry.
 * @returns The file descriptor instance created in the poller, or `NULL` if an error occurred.
 */
PollerEntry poller_register_fd(
    Poller poller,
    int fd,
    PollerInterests interests,
    void* data,
    PollerEntryHandlers handlers
);

/**
 * Removes an entry from its poller.
 *
 * If the poller is currently in the middle of a `poller_wait` call, the entry is not immediatly
 * removed but rather marked for removal at the end of the polling cycle.
 */
int poller_unregister(PollerEntry entry);

/**
 * Updates the interests for a poller entry.
 *
 * @param entry The poller entry to update.
 * @param interests The events of interest to set on the poller entry.
 * @return 0 on success.
 */
int poller_set_entry_interests(PollerEntry entry, PollerInterests interests);

/**
 * Waits for events to occur on any entry in the poller.
 *
 * @param poller The poller instance.
 * @param timeout_ms The maximum amount of time to wait for events, measured in milliseconds. If 0,
 *        the poller will handle pending events and return immediately. If -1, the poller will wait
 *        indefinitely.
 * @returns The amount of fd entries updated, 0 if the timeout expired, or -1 if an error or
 *          interruption occurred (in which case `errno` is set appropriately).
 */
int poller_wait(Poller poller, int timeout_ms);

#endif
