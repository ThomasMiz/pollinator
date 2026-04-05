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
} EchoClientState;

static void echo_accept_connection_handler(PollerEntry entry, int fd, void* data);

static void echo_client_read_handler(PollerEntry entry, int fd, void* data);
static void echo_client_write_handler(PollerEntry entry, int fd, void* data);
static void echo_client_free_handler(PollerEntry entry, int fd, void* data);

PollerEntry echo_register_server(Poller poller, int socket_fd) {
    PollerEntryHandlers handlers = {
        .on_readable = &echo_accept_connection_handler,
        .on_writeable = NULL,
        .on_freeing = NULL
    };

    PollerEntry entry = poller_register_fd(poller, socket_fd, POLLER_INTEREST_READ, poller, handlers);
    if (entry == NULL) {
        return NULL;
    }

    return entry;
}

static void echo_accept_connection_handler(PollerEntry entry, int fd, void* data) {
    int client_socket_fd = -1;
    EchoClientState* state = NULL;
    char* state_buf = NULL;

    struct sockaddr_storage clientAddress;
    socklen_t clientAddressLen = sizeof(clientAddress);
    client_socket_fd = accept(fd, (struct sockaddr*) &clientAddress, &clientAddressLen);
    if (client_socket_fd < 0) {
        perror("echo_accept_connection_handler: accept");
        goto echo_accept_connection_handler_error;
    }

    state = malloc(sizeof(EchoClientState));
    if (state == NULL) {
        perror("echo_accept_connection_handler: malloc state");
        goto echo_accept_connection_handler_error;
    }

    size_t capacity = CLIENT_BUFFER_CAPACITY;
    state_buf = malloc(capacity);
    if (state_buf == NULL) {
        perror("echo_accept_connection_handler: malloc state buf");
        goto echo_accept_connection_handler_error;
    }

    state->buf = state_buf;
    state->buf_size = 0;
    state->buf_capacity = capacity;

    Poller poller = (Poller) data;

    PollerEntryHandlers handlers = {
        .on_readable = &echo_client_read_handler,
        .on_writeable = &echo_client_write_handler,
        .on_freeing = &echo_client_free_handler
    };

    poller_register_fd(poller, client_socket_fd, POLLER_INTEREST_READ, state, handlers);
    printf("Received new connection from %s\n", print_socket_address((struct sockaddr*) &clientAddress));
    return;

echo_accept_connection_handler_error:
    if (client_socket_fd >= 0) close(client_socket_fd);
    free(state);
    free(state_buf);
}

static PollerInterests calc_interests_for(const EchoClientState* state) {
    PollerInterests r = POLLER_INTEREST_NOOP;

    if (state->buf_size > 0) {
        r |= POLLER_INTEREST_WRITE;
    }

    if (state->buf_size < state->buf_capacity) {
        r |= POLLER_INTEREST_READ;
    }

    return r;
}

static void echo_client_read_handler(PollerEntry entry, int fd, void* data) {
    EchoClientState* state = (EchoClientState*) data;
    ssize_t amount_read = read(fd, &state->buf[state->buf_size], state->buf_capacity - state->buf_size);

    if (amount_read < 0) {
        poller_unregister(entry);
        close(fd);
        perror("echo_client_read_handler: read buf");
    }

    if (amount_read == 0) {
        poller_unregister(entry);
        close(fd);
        printf("Received EOF from echo client\n");
        return;
    }

    printf("Received %ld bytes from echo client\n", amount_read);

    state->buf_size += amount_read;
    poller_set_entry_interests(entry, calc_interests_for(state));
}

static void echo_client_write_handler(PollerEntry entry, int fd, void* data) {
    EchoClientState* state = (EchoClientState*) data;

    ssize_t amount_written = write(fd, state->buf, state->buf_size);

    if (amount_written < 0) {
        poller_unregister(entry);
        close(fd);
        perror("echo_client_write_handler: write buf");
    }

    printf("Written %ld bytes to client\n", amount_written);

    size_t new_buf_size = state->buf_size - amount_written;
    state->buf_size = new_buf_size;

    if (new_buf_size != 0) {
        memmove(state->buf, &state->buf[amount_written], new_buf_size);
    }

    poller_set_entry_interests(entry, calc_interests_for(state));
}

static void echo_client_free_handler(PollerEntry entry, int fd, void* data) {
    EchoClientState* state = (EchoClientState*) data;

    free(state->buf);
    free(state);
}
