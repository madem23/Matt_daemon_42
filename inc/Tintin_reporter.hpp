#pragma once

# include <fstream>
# include <ctime>
# include <vector>
# include <algorithm>
# include <dirent.h>
# include "matt_daemon.hpp"

const int           MAX_ARCHIVES = 5;
const std::string   EMAIL_ADDRESS = "root";

class Tintin_reporter {

    public:

        Tintin_reporter(void);
        Tintin_reporter(const Tintin_reporter& cpy);
        Tintin_reporter& operator= (const Tintin_reporter& rhs);
        ~Tintin_reporter(void);
    
        void    log(e_logtype type, std::string message);
        void    log_signal(void);
        size_t  get_log_size(void) const;

    private:

        std::string     _log_path;
        std::ofstream   _ofs;
        std::string     _mail_to;
        
        
        void            send_mail(const std::string& message);
        std::string     get_timestamp(void);
        void            archive_log(void);
        void            cleanup_old_archives(void);
};