#pragma once

# include "matt_daemon.hpp"
# include <netinet/in.h>
# include <string.h>
# include <fcntl.h>
# include <sys/poll.h>
# include <cerrno>

class Server {

    public:

        Server(void);
        Server(const int port, Tintin_reporter* tintin);
        Server(const Server& cpy);
        Server& operator= (const Server& rhs);
        ~Server(void);

        void        run();

    private:


        int                 _port;
        int                 _server_fd;
        int                 _addrlen;
        SOCKADDR_IN         _address;
        struct pollfd       _fds[4];
        Tintin_reporter*    _tintin;
        time_t              _start_time;

        void    init_address(void);
        void    create_socket(void);
        void    init_fds(void);
        void    close_sockets(void);
        e_loopaction    handle_poll_result(const int& ret);
        void    handle_listening_socket(int& i, int& listening_failures);
        e_loopaction    handle_client_socket(int& client_idx);
        void            send_response(int client_idx, const std::string& msg);
        std::string     cmd_time(void);
        std::string     cmd_uptime(void);
        std::string     cmd_status(void);
};