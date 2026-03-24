#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include "poller.h"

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
    int serverSocket = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket < 0) {
        perror("[ERR] socket()");
        exit(1);
    }

    // We want to bind our socket on IPv6 listening on all available IP addresses on port SOURCE_PORT.
    struct sockaddr_in6 srcSocket;
    memset((char*)&srcSocket, 0, sizeof(srcSocket));
    srcSocket.sin6_family = AF_INET6;
    srcSocket.sin6_port = htons(SOURCE_PORT);
    memcpy(&srcSocket.sin6_addr, &in6addr_any, sizeof(in6addr_any));

    if (bind(serverSocket, (struct sockaddr*)&srcSocket, sizeof(srcSocket)) != 0) {
        perror("[ERR] bind()");
        exit(1);
    }

    if (listen(serverSocket, MAX_PENDING_CONNECTION_REQUESTS) != 0) {
        perror("[ERR] listen()");
        exit(1);
    }

    // Get the local address at which our socket was found, for nothing more than printing it out.
    struct sockaddr_storage boundAddress;
    socklen_t boundAddressLen = sizeof(boundAddress);
    if (getsockname(serverSocket, (struct sockaddr*)&boundAddress, &boundAddressLen) >= 0) {
        char addrBuffer[128];
        printSocketAddress((struct sockaddr*)&boundAddress, addrBuffer);
        printf("[INF] Binding to %s\n", addrBuffer);
    } else {
        perror("[WRN] Failed to getsockname()");
    }

    // Create fd poller
    TPoller poller = poller_new();
    if (poller == NULL) {
        perror("poller_new");
        exit(1);
    }

    TPollerEntryHandlers handlers = {
        .onReadable = NULL,
        .onWriteable = NULL
    };

    TPollerEntry serverSocketEntry = poller_register_fd(poller, serverSocket, POLLER_INTEREST_READWRITE, NULL, handlers);
    if (serverSocketEntry == NULL) {
        perror("poller_register_fd serverSocketEntry");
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