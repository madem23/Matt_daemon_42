#pragma once

class Tintin_reporter;

# include <signal.h>

typedef struct sockaddr_in  SOCKADDR_IN;
typedef struct sockaddr SOCKADDR;
const int MAX_USERS = 3;
const int MAX_SOCKETS = MAX_USERS + 1;
const int BUFFER_SIZE = 1024;

enum e_logtype {
    INFO,
    LOG,
    ERROR
};

enum e_loopaction {
    CONTINUE,
    SHUTDOWN,
    PROCEED
};

# include "Tintin_reporter.hpp"

void    create_daemon(Tintin_reporter& tintin);
int     create_lock();
void    release_lock(const int fd);
void    handle_signals(void);
bool    is_loggable_signal(int signal);

extern volatile sig_atomic_t   g_signal_received;