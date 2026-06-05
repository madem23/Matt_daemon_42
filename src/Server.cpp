#include "../inc/Server.hpp"

Server::Server(void):
    _port(0),
    _server_fd(-1),
    _addrlen(0),
    _tintin(NULL),
    _start_time(time(NULL))
{
    bzero(&_address, sizeof(_address));
    bzero(_fds, sizeof(_fds));
}

Server::Server(const int port, Tintin_reporter* tintin):
    _port(port),
    _server_fd(-1),
    _addrlen(0),
    _tintin(tintin),
    _start_time(time(NULL))
{
    _tintin->log(INFO, "Creating server...");
    init_address();
    create_socket();
    init_fds();
    _tintin->log(INFO, "Server created.");
}

Server::Server(const Server& cpy):
    _port(cpy._port),
    _server_fd(-1),
    _addrlen(cpy._addrlen),
    _address(cpy._address),
    _tintin(cpy._tintin),
    _start_time(cpy._start_time)
{
    init_fds();
}

Server& Server::operator= (const Server& rhs) {
    if (this != &rhs) {
        close_sockets();
        _port = rhs._port;
        _addrlen = rhs._addrlen;
        _address = rhs._address;
        _tintin = rhs._tintin;
        _start_time = rhs._start_time;
        init_fds();
    }
    return *this;
}

void Server::init_address() {
    _address.sin_family = AF_INET;
    _address.sin_addr.s_addr = htonl(INADDR_ANY);
    _address.sin_port = htons(_port);
    bzero(_address.sin_zero, sizeof(_address.sin_zero));
    _addrlen = sizeof(_address);
}

void Server::create_socket() {
    _server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_server_fd < 0)
        throw std::runtime_error("Server socket creation error");
    int opt = 1;
    setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    if (bind(_server_fd, (SOCKADDR *)&_address, sizeof(_address)) < 0)
        throw std::runtime_error("Server socket binding error");
    if (listen(_server_fd, MAX_USERS) < 0)
        throw std::runtime_error("Server socket listening error");
    fcntl(_server_fd, F_SETFL, O_NONBLOCK);
}

void Server::init_fds() {
    bzero(_fds, sizeof(_fds));
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (i == 0)
            _fds[i].fd = _server_fd;
        else
            _fds[i].fd = -1;
        _fds[i].events = POLLIN;
    }
}

e_loopaction    Server::handle_poll_result(const int& ret) {
    if (ret < 0) {
        if (errno != EINTR)
            _tintin->log(ERROR, "Poll error.");
        return e_loopaction::CONTINUE;
    }
    return e_loopaction::PROCEED;
}

void Server::handle_listening_socket(int& i, int &listening_failures) {
    if (_fds[i].revents & POLLNVAL)
        throw std::runtime_error("Invalid listening socket fd.");
    if (_fds[i].revents & POLLERR) {
        if (listening_failures < 3) {
            _tintin->log(ERROR, "Listening socket failure.");
            listening_failures++;
            return;
        }
        else
            throw std::runtime_error("Too many listening failures, server shut down.");
    }
    if (_fds[i].revents & POLLIN) {
        listening_failures = 0;
        int incoming_fd = accept(_server_fd, nullptr, nullptr);
        if (incoming_fd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
                return;
            throw std::runtime_error("accept() error.");
        }
        _tintin->log(INFO, "User connection detected.");
        int free_socket = -1;
        for (int j = 1; j < MAX_SOCKETS; j++) {
            if (_fds[j].fd == -1) {
                _fds[j].fd = incoming_fd;
                free_socket = j;
                break;
            }
        }
        if (free_socket == -1) {
            _tintin->log(ERROR, "Too many concurrent connections.");
            std::string msg = "Too many concurrent connections.\n";
            send(incoming_fd, msg.c_str(), msg.size(), 0);
            close(incoming_fd);
        }
    }
}

e_loopaction Server::handle_client_socket(int& client_idx) {
    char    buffer[BUFFER_SIZE];
    if (_fds[client_idx].revents & (POLLNVAL | POLLERR)) {
        _tintin->log(ERROR, "Client polling error.");
        close(_fds[client_idx].fd);
        _fds[client_idx].fd = -1;
        return e_loopaction::CONTINUE;
    }
    if (_fds[client_idx].revents & POLLHUP) {
        _tintin->log(INFO, "User connection was closed.");
        close(_fds[client_idx].fd);
        _fds[client_idx].fd = -1;
        return e_loopaction::CONTINUE;
    }
    if (_fds[client_idx].revents & POLLIN) {
        bzero(buffer, BUFFER_SIZE);
        int rc = read(_fds[client_idx].fd, buffer, BUFFER_SIZE);
        if (rc < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
                return e_loopaction::CONTINUE;
            _tintin->log(ERROR, "Client error, closing connection.");
            close(_fds[client_idx].fd);
            _fds[client_idx].fd = -1;
        }
        else if (rc == 0) {
            _tintin->log(INFO, "User connection was closed.");
            close(_fds[client_idx].fd);
            _fds[client_idx].fd = -1;
        }
        else {
            std::string user_input(buffer, rc);
            if (!user_input.empty() && user_input[user_input.size() - 1] == '\n')
                user_input.erase(user_input.size() - 1);
            if (!user_input.empty() && user_input[user_input.size() - 1] == '\r')
                user_input.erase(user_input.size() - 1);
            if (user_input.compare("quit") == 0) {
                _tintin->log(INFO, "Request quit");
                g_signal_received = -1;
                return e_loopaction::SHUTDOWN;
            } else if (user_input.compare("time") == 0) {
                _tintin->log(INFO, "Request time");
                send_response(client_idx, cmd_time());
            } else if (user_input.compare("uptime") == 0) {
                _tintin->log(INFO, "Request uptime");
                send_response(client_idx, "Uptime: " + cmd_uptime());
            } else if (user_input.compare("status") == 0) {
                _tintin->log(INFO, "Request status");
                send_response(client_idx, cmd_status());
            } else {
                _tintin->log(LOG, "User input: " + user_input);
            }
        }
    }
    return e_loopaction::PROCEED;
}

void Server::run() {
    int listening_failures = 0;
    while (g_signal_received == 0) {
        int ret = poll(_fds, MAX_SOCKETS, -1);
        if (handle_poll_result(ret) == e_loopaction::CONTINUE)
            continue;
        for (int i = 0; i < MAX_SOCKETS; i++) {
            if (_fds[i].revents == 0)
                continue;
            if (_fds[i].fd == _server_fd)
                handle_listening_socket(i, listening_failures);
            else if (handle_client_socket(i) == e_loopaction::SHUTDOWN)
                break;
        }
    }
}

void Server::close_sockets(void) {
    for (int i = 0; i < MAX_SOCKETS; i++) {
        if (_fds[i].fd >= 0) {
            close(_fds[i].fd);
            _fds[i].fd = -1;
        }
    }
    _server_fd = -1;
}

void Server::send_response(int client_idx, const std::string& msg) {
    std::string response = msg + "\n";
    send(_fds[client_idx].fd, response.c_str(), response.size(), 0);
}

std::string Server::cmd_time(void) {
    time_t      rawtime;
    struct tm*  timeinfo;
    char        buf[32];
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", timeinfo);
    return std::string(buf);
}

std::string Server::cmd_status(void) {
    int clients = 0;
    for (int j = 1; j < MAX_SOCKETS; j++)
        if (_fds[j].fd != -1) clients++;
    std::string result;
    result += "PID     : " + std::to_string(getpid()) + "\n";
    result += "Uptime  : " + cmd_uptime() + "\n";
    result += "Clients : " + std::to_string(clients) + "/" + std::to_string(MAX_USERS) + "\n";
    result += "Log size: " + std::to_string(_tintin->get_log_size()) + " bytes";
    return result;
}

std::string Server::cmd_uptime(void) {
    long elapsed = static_cast<long>(time(NULL) - _start_time);
    int days    = elapsed / 86400;
    int hours   = (elapsed % 86400) / 3600;
    int minutes = (elapsed % 3600) / 60;
    int seconds = elapsed % 60;
    char buf[64];
    snprintf(buf, sizeof(buf), "%dd %dh %dm %ds", days, hours, minutes, seconds);
    return std::string(buf);
}

Server::~Server(void) {
    close_sockets();
    bzero(_fds, sizeof(_fds));
    _port = 0;
    _addrlen = 0;
}