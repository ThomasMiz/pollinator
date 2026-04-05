#ifndef _ECHO_H_
#define _ECHO_H_

#include "poller.h"

PollerEntry echo_register_server(Poller poller, int socket_fd);

#endif
