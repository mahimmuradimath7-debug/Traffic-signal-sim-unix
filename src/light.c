#include "light.h"
#include "common.h"
#include "events.h"

#include <string.h>

enum { REQ_NONE = 0, REQ_GREEN, REQ_YELLOW, REQ_RED, REQ_TERM };

/* Written by the signal handler, read by the main loop. */
static volatile sig_atomic_t g_request = REQ_NONE;

static void on_signal(int sig)
{
    switch (sig) {
    case SIGUSR1: g_request = REQ_GREEN;  break;
    case SIGUSR2: g_request = REQ_YELLOW; break;
    case SIGHUP:  g_request = REQ_RED;    break;
    case SIGTERM: g_request = REQ_TERM;   break;
    default:      break;
    }
}

static void report(int fd, int id, int state, const char *note)
{
    event_t ev;

    event_fill(&ev, EV_LIGHT, id, state, 0, note);
    if (event_send(fd, &ev) == -1)
        _exit(1);               /* monitor is gone - nothing left to do */
}

void light_run(int id, int pipe_wfd, const sigset_t *wait_mask)
{
    struct sigaction sa;
    int state = STATE_RED;

    /* Ctrl-C is delivered to the whole foreground process group; the
     * controller alone decides when the lights stop. */
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) == -1 ||
        sigaction(SIGPIPE, &sa, NULL) == -1) {
        perror("light: sigaction(ignore)");
        _exit(1);
    }

    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGUSR1, &sa, NULL) == -1 ||
        sigaction(SIGUSR2, &sa, NULL) == -1 ||
        sigaction(SIGHUP,  &sa, NULL) == -1 ||
        sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("light: sigaction(handler)");
        _exit(1);
    }

    report(pipe_wfd, id, state, "ready");

    for (;;) {
        /* The control signals are blocked, so checking g_request and then
         * sleeping cannot lose a wake-up: sigsuspend() unblocks them
         * atomically while it waits. */
        while (g_request == REQ_NONE)
            sigsuspend(wait_mask);          /* always returns -1/EINTR */

        int req = g_request;
        g_request = REQ_NONE;

        if (req == REQ_TERM)
            break;

        state = (req == REQ_GREEN)  ? STATE_GREEN
              : (req == REQ_YELLOW) ? STATE_YELLOW
              :                       STATE_RED;
        report(pipe_wfd, id, state, "");
    }

    close(pipe_wfd);
    _exit(0);
}
