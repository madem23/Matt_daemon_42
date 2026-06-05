#include "../inc/matt_daemon.hpp"
#include <iostream>
#include <unistd.h>
#include <sys/stat.h>

static void check_fork_error(const int pid) {
    if (pid < 0)
        throw std::runtime_error("Failed to fork daemon process.");
}

static void terminate_parent(const int pid) {
    if (pid > 0)
        exit(EXIT_SUCCESS);
}

static void detach_session_from_terminal() {
    if (setsid() < 0)
        throw std::runtime_error("Failed to detach daemon process from terminal session.");
}

static void change_working_directory() {
    if (chdir("/") < 0)
        throw std::runtime_error("Failed to set working directory for daemon process.");
}

static void close_standard_file_descriptors() {
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
}

void create_daemon(Tintin_reporter& tintin) {
    tintin.log(INFO, "Entering Daemon mode...");
    const int pid = fork();
    check_fork_error(pid);
    terminate_parent(pid);
    detach_session_from_terminal();
    change_working_directory();
    close_standard_file_descriptors();
    umask(0);
    tintin.log(INFO, "Daemon started successfully. PID: " + std::to_string(getpid()) + ".");
}
