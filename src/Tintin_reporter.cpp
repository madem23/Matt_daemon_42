#include "../inc/Tintin_reporter.hpp"
#include "../inc/matt_daemon.hpp"
#include <sys/stat.h>
#include <cerrno>

void ensure_log_directory_exists() {
    const char* log_dir = "/var/log/matt_daemon";
    struct stat st;
    if (stat(log_dir, &st) == 0) {
        if (!S_ISDIR(st.st_mode))
            throw std::runtime_error("Log path exists but is not a directory.");
        return;
    }
    if (errno != ENOENT)
        throw std::runtime_error("Failed to stat log directory.");
    if (mkdir(log_dir, 0755) != 0 && errno != EEXIST)
        throw std::runtime_error("Failed to create log directory.");
}

Tintin_reporter::Tintin_reporter(void):
    _log_path("/var/log/matt_daemon/matt_daemon.log"),
    _mail_to(EMAIL_ADDRESS)
{
    ensure_log_directory_exists();
    _ofs.open(_log_path.c_str(), std::ofstream::app);
    if (!_ofs.is_open())
        throw std::runtime_error("Failed to open log file.");
}

Tintin_reporter::Tintin_reporter(const Tintin_reporter& cpy):
    _log_path(cpy._log_path),
    _mail_to(EMAIL_ADDRESS)
{
    ensure_log_directory_exists();
    _ofs.open(_log_path.c_str(), std::ofstream::app);
    if (!_ofs.is_open())
        throw std::runtime_error("Failed to open log file in copy constructor.");
}

Tintin_reporter::~Tintin_reporter(void) {
    if (_ofs.is_open())
        _ofs.close();
    archive_log();
    cleanup_old_archives();
}

Tintin_reporter& Tintin_reporter::operator= (const Tintin_reporter& rhs) {
    if (this != &rhs) {
        ensure_log_directory_exists();
        std::ofstream new_stream(rhs._log_path.c_str(), std::ofstream::app);
        if (!new_stream.is_open())
            throw std::runtime_error("Failed to open log file in assignment.");
        if (_ofs.is_open())
            _ofs.close();
        _ofs.swap(new_stream);
        _log_path = rhs._log_path;
        _mail_to = rhs._mail_to;
    }
    return *this;
}

std::string Tintin_reporter::get_timestamp(void) {
    time_t      rawtime;
    struct tm*  timeinfo;
    char        timestamp[22];
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(timestamp, 22, "[%d/%m/%Y-%H:%M:%S]", timeinfo);
    return timestamp;
}

void Tintin_reporter::log(e_logtype type, std::string message) {
    _ofs << get_timestamp();
    switch(type) {
        case INFO:
            _ofs << " [ INFO ] ";
            break;
        case ERROR:
            _ofs << " [ ERROR ] ";
            break;
        default:
            _ofs << " [ LOG ] ";
    }
    _ofs << "- Matt_daemon : " << message << std::endl;
    if (type == ERROR)
        send_mail(message);
}

size_t Tintin_reporter::get_log_size(void) const {
    struct stat st;
    if (stat(_log_path.c_str(), &st) == 0)
        return st.st_size;
    return 0;
}

void Tintin_reporter::archive_log(void) {
    struct stat st;
    if (stat(_log_path.c_str(), &st) != 0)
        return;
    time_t      rawtime;
    struct tm*  timeinfo;
    char        timestamp[32];
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d_%H-%M-%S", timeinfo);
    std::string archive_path = "/var/log/matt_daemon/matt_daemon_" + std::string(timestamp) + ".log";
    rename(_log_path.c_str(), archive_path.c_str());
}

void Tintin_reporter::cleanup_old_archives(void) {
    const char* log_dir = "/var/log/matt_daemon";
    DIR*            dir = opendir(log_dir);
    if (!dir)
        return;
    std::vector<std::string>    archives;
    struct dirent*              entry;
    while ((entry = readdir(dir)) != NULL) {
        std::string name = entry->d_name;
        if (name.substr(0, 12) == "matt_daemon_" && name.size() > 4
            && name.substr(name.size() - 4) == ".log")
            archives.push_back(name);
    }
    closedir(dir);
    std::sort(archives.begin(), archives.end());
    while (archives.size() > MAX_ARCHIVES) {
        std::string to_delete = std::string(log_dir) + "/" + archives[0];
        unlink(to_delete.c_str());
        archives.erase(archives.begin());
    }
}

void Tintin_reporter::log_signal() {
    std::string signal;
    switch(g_signal_received) {
        case SIGHUP:
            signal = "SIGHUP";
            break;
        case SIGINT:
            signal = "SIGINT";
            break;
        case SIGQUIT:
            signal = "SIGQUIT";
            break;
        case SIGUSR1:
            signal = "SIGUSR1";
            break;
        case SIGUSR2:
            signal = "SIGUSR2";
            break;
        case SIGTERM:
            signal = "SIGTERM";
            break;
    };
    log(INFO, "Signal received: " + signal);
}

void Tintin_reporter::send_mail(const std::string& message) {
    std::string cmd = "echo '" + message + "' | mail -s '[Matt_daemon] ERROR' " + _mail_to;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (pipe)
        pclose(pipe);
}