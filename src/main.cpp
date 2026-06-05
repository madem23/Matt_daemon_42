#include <iostream>
#include <unistd.h>
#include <signal.h>
#include <sys/poll.h>
#include "../inc/matt_daemon.hpp"
#include "../inc/Tintin_reporter.hpp"
#include "../inc/Server.hpp"

static void enforce_root() {
    if (getuid() != 0) {
        std::cerr << "Error: This program must be run as root." << std::endl;
        exit(EXIT_FAILURE);
    }
}

void    start_server(Tintin_reporter& tintin, int& exit_status) {
    try {
        Server  server(4242, &tintin);
        create_daemon(tintin);
        handle_signals();
        server.run();
        if (is_loggable_signal(g_signal_received))
            tintin.log_signal();
        exit_status = EXIT_SUCCESS;
    }
    catch (const std::exception& e) {
        tintin.log(ERROR, std::string(e.what()));
        exit_status = EXIT_FAILURE;
    }
}

void    unlock_file(Tintin_reporter& tintin, int& exit_status, int& lock_fd) {
    if (lock_fd >= 0) {
        try {
            release_lock(lock_fd);
        }
        catch (const std::exception& e) {
            tintin.log(ERROR, std::string(e.what()));
            exit_status = EXIT_FAILURE;
        }
    }
}

int main () {
    enforce_root();
    int             lock_fd = -1;
    int             exit_status = EXIT_FAILURE;

    try {
        lock_fd = create_lock();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    Tintin_reporter tintin;
    tintin.log(INFO, "Starting program...");
    start_server(tintin, exit_status);
    unlock_file(tintin, exit_status, lock_fd);
    tintin.log(INFO, "Quitting.");
    return exit_status;
}