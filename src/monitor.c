#include "monitor.h"
#include "events.h"

#include <fcntl.h>
#include <signal.h>
#include <string.h>

typedef struct {
    int   state[NUM_LIGHTS];
    pid_t pid[NUM_LIGHTS];
    char  phase[64];
    int   remaining;
    char  last[128];
    pid_t ctrl_pid;
    pid_t self_pid;
} view_t;

/* write() the whole buffer, ignoring errors (display is best effort). */
static void write_all(int fd, const char *buf, size_t len)
{
    while (len > 0) {
        ssize_t n = write(fd, buf, len);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            return;
        }
        buf += n;
        len -= (size_t)n;
    }
}

static const char *state_box(int state)
{
    switch (state) {
    case STATE_GREEN:  return "\033[42;30m GREEN  \033[0m";
    case STATE_YELLOW: return "\033[43;30m YELLOW \033[0m";
    default:           return "\033[41;97m  RED   \033[0m";
    }
}

static void render(int fd, const view_t *v)
{
    char buf[4096];
    int  n = 0;

#define P(...)                                                              \
    do {                                                                    \
        if (n < (int)sizeof buf)                                            \
            n += snprintf(buf + n, sizeof buf - (size_t)n, __VA_ARGS__);    \
    } while (0)

    P("\033[H");
    P(" \033[1mTRAFFIC SIGNAL SIMULATION\033[0m  (Unix processes, signals, pipe)\033[K\n");
    P(" ------------------------------------------------------------\033[K\n");
    P("\033[K\n");
    P("                         NORTH\033[K\n");
    P("                       %s\033[K\n", state_box(v->state[LIGHT_NORTH]));
    P("\033[K\n");
    P("      WEST                  +                 EAST\033[K\n");
    P("    %s                      %s\033[K\n",
      state_box(v->state[LIGHT_WEST]), state_box(v->state[LIGHT_EAST]));
    P("\033[K\n");
    P("                       %s\033[K\n", state_box(v->state[LIGHT_SOUTH]));
    P("                         SOUTH\033[K\n");
    P(" ------------------------------------------------------------\033[K\n");
    P(" Phase : %-24s Time left: %2d s\033[K\n", v->phase, v->remaining);
    P(" Last  : %-60.60s\033[K\n", v->last);
    P(" PIDs  : controller %d | N %d | S %d | E %d | W %d | monitor %d\033[K\n",
      (int)v->ctrl_pid, (int)v->pid[LIGHT_NORTH], (int)v->pid[LIGHT_SOUTH],
      (int)v->pid[LIGHT_EAST], (int)v->pid[LIGHT_WEST], (int)v->self_pid);
    P(" ------------------------------------------------------------\033[K\n");
    P(" Ctrl-C            : stop the simulation\033[K\n");
    P(" kill -USR1 %-7d : emergency vehicle override\033[K\n", (int)v->ctrl_pid);
    P(" kill -USR2 %-7d : pedestrian crossing request\033[K\n", (int)v->ctrl_pid);
#undef P
    if (n >= (int)sizeof buf)
        n = (int)sizeof buf - 1;
    write_all(fd, buf, (size_t)n);
}

static void format_line(const event_t *ev, char *out, size_t outsz)
{
    char ts[16];
    struct tm tm;

    localtime_r(&ev->ts, &tm);
    strftime(ts, sizeof ts, "%H:%M:%S", &tm);

    switch (ev->type) {
    case EV_LIGHT:
        snprintf(out, outsz, "[%s] %s light (pid %d) -> %s%s%s", ts,
                 light_name(ev->id), (int)ev->pid, state_name(ev->state),
                 ev->text[0] ? " " : "", ev->text[0] ? ev->text : "");
        break;
    case EV_PHASE:
        snprintf(out, outsz, "[%s] PHASE: %s", ts, ev->text);
        break;
    default:
        snprintf(out, outsz, "[%s] %s", ts, ev->text);
        break;
    }
}

void monitor_run(int pipe_rfd, const config_t *cfg)
{
    struct sigaction sa;
    view_t  v;
    event_t ev;
    char    line[256];
    int     logfd, tty, r;

    /* Only the controller decides when the monitor stops (via pipe EOF). */
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) == -1 ||
        sigaction(SIGPIPE, &sa, NULL) == -1) {
        perror("monitor: sigaction");
        _exit(1);
    }

    memset(&v, 0, sizeof v);
    snprintf(v.phase, sizeof v.phase, "starting");
    v.ctrl_pid = getppid();
    v.self_pid = getpid();

    logfd = open(cfg->logfile, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (logfd == -1)
        fprintf(stderr, "monitor: cannot open log '%s': %s (logging disabled)\n",
                cfg->logfile, strerror(errno));

    tty = !cfg->plain && isatty(STDOUT_FILENO);
    if (tty)
        {
        const char *init = "\033[2J\033[H\033[?25l";
        write_all(STDOUT_FILENO, init, strlen(init));
    }

    if (logfd != -1) {
        time_t now = time(NULL);
        struct tm tm;
        char ts[32];
        localtime_r(&now, &tm);
        strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", &tm);
        snprintf(line, sizeof line, "===== session started %s =====\n", ts);
        write_all(logfd, line, strlen(line));
    }

    while ((r = event_recv(pipe_rfd, &ev)) > 0) {
        int loggable = 1;

        switch (ev.type) {
        case EV_LIGHT:
            if (ev.id >= 0 && ev.id < NUM_LIGHTS) {
                v.state[ev.id] = ev.state;
                v.pid[ev.id]   = ev.pid;
            }
            break;
        case EV_TICK:
            snprintf(v.phase, sizeof v.phase, "%s", ev.text);
            v.remaining = ev.value;
            loggable = 0;
            break;
        case EV_PHASE:
            snprintf(v.phase, sizeof v.phase, "%s", ev.text);
            break;
        default:
            break;
        }

        if (loggable) {
            format_line(&ev, line, sizeof line);
            snprintf(v.last, sizeof v.last, "%s", line);
            strcat(line, "\n");
            if (logfd != -1)
                write_all(logfd, line, strlen(line));
            if (!tty)
                write_all(STDOUT_FILENO, line, strlen(line));
        }
        if (tty)
            render(STDOUT_FILENO, &v);
    }

    if (r == -1)
        perror("monitor: read");

    if (tty)
        write_all(STDOUT_FILENO, "\033[?25h\n", 7);
    if (logfd != -1) {
        const char *end = "===== session ended =====\n";
        write_all(logfd, end, strlen(end));
        close(logfd);
    }
    close(pipe_rfd);
    _exit(r == -1 ? 1 : 0);
}
