#include "../inc/matt_daemon.hpp"
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/file.h>

int create_lock() {
    int fd = open("/var/lock/matt_daemon.lock", O_RDWR | O_CREAT, 0644);
    if (fd < 0)
        throw std::runtime_error("Failed to create lock file.");
    if (flock(fd, LOCK_EX | LOCK_NB) < 0) {
        throw std::runtime_error("Error: Can't open: /var/lock/matt_daemon.lock, the daemon is already running.");
    }
    return fd;
}

void release_lock(int fd) {
    flock(fd, LOCK_UN);
    close(fd);
    if (unlink("/var/lock/matt_daemon.lock") < 0)
        throw std::runtime_error("Failed to release lock file.");
}