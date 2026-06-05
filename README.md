# matt_daemon

Matt_daemon is a UNIX daemon written in C++ that runs in the background and listens on port 4242. It logs all received messages to `/var/log/matt_daemon/matt_daemon.log` with timestamps.

**Key behaviors:**
- Must be run as root
- Only one instance can run at a time (enforced via `/var/lock/matt_daemon.lock`)
- Accepts up to 3 simultaneous TCP clients
- Logs every client message; shuts down cleanly on `quit` or any interceptable signal (SIGHUP, SIGINT, SIGQUIT, SIGUSR1, SIGUSR2, SIGTERM)

---

## TO RUN:
```sudo apt-get install -y mailutils``` (if mail command not yet installed on host)
sudo apt-get install -y postfix (pick Local only when asked)
```make```
```sudo ./Matt_daemon```

## TO USE :
### Cheking if it's running
```ps aux | grep Matt_daemon```
```ls /var/lock/matt_daemon.lock```

### Sending messages
```nc localhost 4242```
NB: `quit` stops the daemon.

### Reading logs
```tail -f /var/log/matt_daemon/matt_daemon.log```

### Stopping the daemon
1. Sending `quit` to port 4242
2. Via signal :
```sudo kill -15 <PID>   # SIGTERM```
```sudo kill -1  <PID>   # SIGHUP```
SIGINT	2
SIGQUIT	3
SIGTERM	15

## BONUS FEATURES:

### Available daemon commands (via `nc localhost 4242`)
| Command  | Response |
|----------|----------|
| `time`   | Current date and time |
| `uptime` | Time elapsed since daemon start |
| `status` | PID, uptime, connected clients, log file size |
| `quit`   | Gracefully shuts down the daemon |

### Log archival
On every shutdown, the current `matt_daemon.log` is renamed to `matt_daemon_YYYY-MM-DD_HH-MM-SS.log` and a fresh log file is created on the next start. Only the 5 most recent archives are kept — older ones are deleted automatically.

### Email alerts on ERROR
Every `[ ERROR ]` log entry triggers an email to `root` (aliased to the local user via `/etc/aliases`).

**Setup required:**
```bash
sudo apt-get install -y mailutils postfix   # pick "Local only" when prompted
```

**How it works:**
- `Tintin_reporter::log()` calls `send_mail()` whenever `type == ERROR`
- `send_mail()` runs `echo '<message>' | mail -s '[Matt_daemon] ERROR' root` via `popen()`
- `root` is aliased to the local user in `/etc/aliases`, so mail lands in local Unix mailboxes `/var/mail/<user>` thanks to the Mail Transfer Agent postfix.

**Check received mail:**
```bash
cat /var/mail/<user>
```

**Note:** on a real server, replacing `root` with an external address and configuring an SMTP relay (e.g. msmtp + Gmail App Password) would allow sending to any email address — the code requires no changes.

---

## DEV NOTES:
`/var/lock/matt_daemon.lock` is a sentinel file — it serves two purposes:

1. Visible indicator: a classic UNIX convention where daemons leave a `.lock` or `.pid` file in `/var/lock/` or `/var/run/` so other processes and users can detect them.

2. `flock` support: `flock()` needs a file descriptor to operate, so a real file is required as the lock target. This guarantees that only one instance of the daemon is running at a time.

Note: upon program crash, the file may outlive the daemon, but the lock, tied to the fd, is always released automatically by the kernel — so the next instance can always start correctly.