#ifndef _ECHO_H_
#define _ECHO_H_

#include "poller.h"

TPollerEntry echo_register_server(TPoller poller, int socketFd);

#endif
