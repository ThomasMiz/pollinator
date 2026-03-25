#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/socket.h>
#include <string.h>
#include "echo.h"
#include "../shared/util.h"

#define CLIENT_BUFFER_CAPACITY 0x2000

typedef struct {
    char* buf;
    size_t buf_size;
    size_t buf_capacity;
} TEchoClientState;

static void echo_accept_connection_handler(TPollerEntry entry, int fd, void* data);

static void echo_client_read_handler(TPollerEntry entry, int fd, void* data);
static void echo_client_write_handler(TPollerEntry entry, int fd, void* data);

TPollerEntry echo_register_server(TPoller poller, int socketFd) {
    TPollerEntryHandlers handlers = {
        .on_readable = &echo_accept_connection_handler,
        .on_writeable = NULL
    };

    TPollerEntry entry = poller_register_fd(poller, socketFd, POLLER_INTEREST_READ, poller, handlers);
    if (entry == NULL) {
        return NULL;
    }

    return entry;
}

static void echo_accept_connection_handler(TPollerEntry entry, int fd, void* data) {
    struct sockaddr_storage clientAddress;
    socklen_t clientAddressLen = sizeof(clientAddress);
    int clientSocketFd = accept(fd, (struct sockaddr*) &clientAddress, &clientAddressLen);
    if (clientSocketFd < 0) {
        perror("echo_accept_connection_handler: accept");
        return;
    }

    // TODO: error handling? lol
    TEchoClientState* state = malloc(sizeof(TEchoClientState));

    size_t capacity = CLIENT_BUFFER_CAPACITY;
    state->buf = malloc(capacity);
    state->buf_size = 0;
    state->buf_capacity = capacity;

    TPoller poller = (TPoller) data;

    TPollerEntryHandlers handlers = {
        .on_readable = &echo_client_read_handler,
        .on_writeable = &echo_client_write_handler
    };

    poller_register_fd(poller, clientSocketFd, POLLER_INTEREST_READ, state, handlers);

    printf("Received new connection from %s\n", printSocketAddress((struct sockaddr*) &clientAddress));
}

static TPollerInterests calc_interests_for(const TEchoClientState* state) {
    TPollerInterests r = POLLER_INTEREST_NOOP;

    if (state->buf_size > 0) {
        r |= POLLER_INTEREST_WRITE;
    }

    if (state->buf_size < state->buf_capacity) {
        r |= POLLER_INTEREST_READ;
    }

    return r;
}

static void echo_client_read_handler(TPollerEntry entry, int fd, void* data) {
    TEchoClientState* state = (TEchoClientState*) data;
    // TODO: error handling here too lmao
    ssize_t amount_read = read(fd, &state->buf[state->buf_size], state->buf_capacity - state->buf_size);
    if (amount_read == 0) {
        // TODO: handle eof xd
    }

    printf("Received %ld bytes from client\n", amount_read);

    state->buf_size += amount_read;
    poller_set_entry_interests(entry, calc_interests_for(state));
}

static void echo_client_write_handler(TPollerEntry entry, int fd, void* data) {
    TEchoClientState* state = (TEchoClientState*) data;

    ssize_t amount_written = write(fd, state->buf, state->buf_size);
    if (amount_written < 0) {
        // TODO: handle errors kek
    }

    printf("Written %ld bytes to client\n", amount_written);

    size_t new_buf_size = state->buf_size - amount_written;
    state->buf_size = new_buf_size;

    if (new_buf_size != 0) {
        memmove(state->buf, &state->buf[amount_written], new_buf_size);
    }

    poller_set_entry_interests(entry, calc_interests_for(state));
}
