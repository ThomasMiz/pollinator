#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include "poller.h"
#include "echo.h"

#include "../shared/util.h"

#define MAX_PENDING_CONNECTION_REQUESTS 5
#define SOURCE_PORT 1080
#define EPOLL_MAX_EVENTS 10

int main(int argc, const char* argv[]) {
    // Disable buffering on stdout and stderr
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    printf("Hello, World!\n");
    
    // Create the socket. We'll use IPv6 only, IPv6 has backwards compatibility with IPv4
    // so by using IPv6, we can also handle incoming IPv4 connections ;)
    int server_socket_fd = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket_fd < 0) {
        perror("[ERR] socket()");
        exit(1);
    }

    // Set socket option to reuse address
    setsockopt(server_socket_fd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int));

    // We want to bind our socket on IPv6 listening on all available IP addresses on port SOURCE_PORT.
    struct sockaddr_in6 src_socket;
    memset((char*)&src_socket, 0, sizeof(src_socket));
    src_socket.sin6_family = AF_INET6;
    src_socket.sin6_port = htons(SOURCE_PORT);
    memcpy(&src_socket.sin6_addr, &in6addr_any, sizeof(in6addr_any));

    if (bind(server_socket_fd, (struct sockaddr*)&src_socket, sizeof(src_socket)) != 0) {
        perror("[ERR] bind()");
        exit(1);
    }

    if (listen(server_socket_fd, MAX_PENDING_CONNECTION_REQUESTS) != 0) {
        perror("[ERR] listen()");
        exit(1);
    }

    // Get the local address at which our socket was found, for nothing more than printing it out.
    struct sockaddr_storage bound_address;
    socklen_t bound_address_len = sizeof(bound_address);
    if (getsockname(server_socket_fd, (struct sockaddr*)&bound_address, &bound_address_len) >= 0) {
        printf("[INF] Binding to %s\n", print_socket_address((struct sockaddr*)&bound_address));
    } else {
        perror("[WRN] Failed to getsockname()");
    }

    // Create fd poller
    Poller poller = poller_new();
    if (poller == NULL) {
        perror("poller_new");
        exit(1);
    }

    PollerEntry echo_server_entry = echo_register_server(poller, server_socket_fd);
    if (echo_server_entry == NULL) {
        perror("echo_register_server");
        exit(1);
    }

    printf("Going into epoll\n");
    while (1) {
        int nfds = poller_wait(poller, 500);
        if (nfds == -1) {
            perror("poller_wait");
            exit(1);
        }

        if (nfds == 0) {
            printf("tick. ");
            continue;
        }

        printf("%d event%s!\n", nfds, nfds == 1 ? "" : "s");
    }

    return 0;
}