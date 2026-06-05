#include <signal.h>
#include <string.h>
#include "../inc/matt_daemon.hpp"

volatile sig_atomic_t g_signal_received = 0;

void handler(int signo) {
    g_signal_received = signo;
}

void handle_signals() {
    signal(SIGPIPE, SIG_IGN);
    struct sigaction sig;
    memset(&sig, 0, sizeof(sig));
    sig.sa_handler = handler;
    sigaction(SIGHUP, &sig, NULL);
    sigaction(SIGINT, &sig, NULL);
    sigaction(SIGQUIT, &sig, NULL);
    sigaction(SIGUSR1, &sig, NULL);
    sigaction(SIGUSR2, &sig, NULL);
    sigaction(SIGTERM, &sig, NULL);
}

bool is_loggable_signal(int signal) {
    return (signal == SIGHUP
        || signal == SIGINT
        || signal == SIGQUIT
        || signal == SIGUSR1
        || signal == SIGUSR2
        || signal == SIGTERM);
}