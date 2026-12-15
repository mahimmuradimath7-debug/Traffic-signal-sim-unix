#include "controller.h"
#include "demo.h"
#include "events.h"
#include "light.h"
#include "monitor.h"

#include <signal.h>
#include <sys/wait.h>

/* Results of hold(). */
enum { HOLD_OK = 0, HOLD_EMERGENCY = 1, HOLD_STOP = 2 };

/* Set from signal handlers, polled by the main loop. */
static volatile sig_atomic_t g_stop  = 0;
static volatile sig_atomic_t g_emerg = 0;
static volatile sig_atomic_t g_ped   = 0;

typedef struct {
    const config_t *cfg;
    int      wfd;                    /* write end of the event pipe       */
    pid_t    light_pid[NUM_LIGHTS];
    pid_t    monitor_pid;
    pid_t    demo_pid;
    int      state[NUM_LIGHTS];      /* controller's view of each light   */
    unsigned cycles, emergencies, pedestrians, changes;
    time_t   start;
} ctrl_t;

static void on_signal(int sig)
{
    switch (sig) {
    case SIGINT:
    case SIGTERM: g_stop  = 1; break;
    case SIGUSR1: g_emerg = 1; break;
    case SIGUSR2: g_ped   = 1; break;
    default:      break;
    }
}

/* ------------------------------------------------------------------ */
/* Events to the monitor                                                */
/* ------------------------------------------------------------------ */

static void ctl_event(ctrl_t *c, int type, int value, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));

static void ctl_event(ctrl_t *c, int type, int value, const char *fmt, ...)
{
    event_t ev;
    va_list ap;

    event_fill(&ev, type, -1, 0, value, NULL);
    va_start(ap, fmt);
    vsnprintf(ev.text, sizeof ev.text, fmt, ap);
    va_end(ap);

    if (c->wfd != -1 && event_send(c->wfd, &ev) == -1) {
        if (errno != EPIPE)
            perror("controller: write(pipe)");
        g_stop = 1;                      /* monitor died: stop everything */
    }
}

/* ------------------------------------------------------------------ */
/* Controlling the lights                                               */
/* ------------------------------------------------------------------ */

static void set_light(ctrl_t *c, int id, int state)
{
    int sig;

    if (c->state[id] == state)
        return;

    sig = (state == STATE_GREEN)  ? SIGUSR1
        : (state == STATE_YELLOW) ? SIGUSR2
        :                           SIGHUP;

    if (kill(c->light_pid[id], sig) == -1) {
        fprintf(stderr, "controller: kill(%s light, pid %d): %s\n",
                light_name(id), (int)c->light_pid[id], strerror(errno));
        g_stop = 1;
        return;
    }
    c->state[id] = state;
    c->changes++;
}

static void set_axis(ctrl_t *c, int axis, int state)
{
    if (axis == AXIS_NS) {
        set_light(c, LIGHT_NORTH, state);
        set_light(c, LIGHT_SOUTH, state);
    } else {
        set_light(c, LIGHT_EAST, state);
        set_light(c, LIGHT_WEST, state);
    }
}

static void set_all_red(ctrl_t *c)
{
    set_axis(c, AXIS_NS, STATE_RED);
    set_axis(c, AXIS_EW, STATE_RED);
}

/* ------------------------------------------------------------------ */
/* Timing                                                               */
/* ------------------------------------------------------------------ */

/* Sleep one second; return early only if a stop (or, if 'abortable', an
 * emergency) request arrives.  Other signals just resume the sleep. */
static void sleep_one_second(int abortable)
{
    struct timespec req = { 1, 0 }, rem;

    while (nanosleep(&req, &rem) == -1) {
        if (errno != EINTR) {
            perror("controller: nanosleep");
            g_stop = 1;
            return;
        }
        if (g_stop || (abortable && g_emerg))
            return;
        req = rem;
    }
}

/* Keep the current lights for 'secs' seconds, sending one tick per second
 * to the monitor.  Returns HOLD_OK / HOLD_EMERGENCY / HOLD_STOP. */
static int hold(ctrl_t *c, int secs, const char *label, int abortable)
{
    int left;

    for (left = secs; left > 0; left--) {
        if (g_stop)
            return HOLD_STOP;
        if (abortable && g_emerg)
            return HOLD_EMERGENCY;
        ctl_event(c, EV_TICK, left, "%s", label);
        sleep_one_second(abortable);
    }
    if (g_stop)
        return HOLD_STOP;
    if (abortable && g_emerg)
        return HOLD_EMERGENCY;
    return HOLD_OK;
}

static void announce(ctrl_t *c, const char *label)
{
    ctl_event(c, EV_PHASE, 0, "%s", label);
}

/* ------------------------------------------------------------------ */
/* Phases                                                               */
/* ------------------------------------------------------------------ */

/* GREEN -> YELLOW -> ALL RED for one axis. */
static int run_axis(ctrl_t *c, int axis)
{
    const char *name = (axis == AXIS_NS) ? "NS" : "EW";
    char label[48];
    int r;

    snprintf(label, sizeof label, "%s GREEN", name);
    announce(c, label);
    set_axis(c, axis, STATE_GREEN);
    if ((r = hold(c, c->cfg->green_secs, label, 1)) != HOLD_OK)
        return r;

    snprintf(label, sizeof label, "%s YELLOW", name);
    announce(c, label);
    set_axis(c, axis, STATE_YELLOW);
    if ((r = hold(c, c->cfg->yellow_secs, label, 1)) != HOLD_OK)
        return r;

    announce(c, "ALL RED (clearance)");
    set_axis(c, axis, STATE_RED);
    return hold(c, c->cfg->allred_secs, "ALL RED (clearance)", 1);
}

static void do_emergency(ctrl_t *c)
{
    g_emerg = 0;
    c->emergencies++;
    set_all_red(c);
    ctl_event(c, EV_MSG, 0, "EMERGENCY vehicle: all RED for %ds",
              c->cfg->emergency_secs);
    announce(c, "EMERGENCY - ALL RED");
    hold(c, c->cfg->emergency_secs, "EMERGENCY - ALL RED", 0);
    g_emerg = 0;                         /* ignore repeats during override */
    ctl_event(c, EV_MSG, 0, "Emergency over: resuming normal cycle");
}

static void do_pedestrian(ctrl_t *c)
{
    g_ped = 0;
    c->pedestrians++;
    set_all_red(c);
    ctl_event(c, EV_MSG, 0, "Pedestrian crossing: WALK for %ds",
              c->cfg->ped_secs);
    announce(c, "PEDESTRIAN WALK");
    hold(c, c->cfg->ped_secs, "PEDESTRIAN WALK", 0);
}

static void main_loop(ctrl_t *c)
{
    ctl_event(c, EV_MSG, 0, "Controller started (pid %d)", (int)getpid());

    while (!g_stop && (c->cfg->cycles == 0 ||
                       c->cycles < (unsigned)c->cfg->cycles)) {
        int axis = AXIS_NS;

        while (axis < NUM_AXES && !g_stop) {
            int r = run_axis(c, axis);

            if (r == HOLD_STOP)
                break;
            if (r == HOLD_EMERGENCY) {
                do_emergency(c);         /* then redo this axis from GREEN */
                continue;
            }
            if (g_ped)
                do_pedestrian(c);        /* lights are all red right now  */
            axis++;
        }
        if (!g_stop) {
            c->cycles++;
            ctl_event(c, EV_MSG, 0, "Cycle %u complete", c->cycles);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Process creation and cleanup                                         */
/* ------------------------------------------------------------------ */

static int spawn_all(ctrl_t *c)
{
    int pfd[2];
    sigset_t block, old, empty;
    struct sigaction sa;
    pid_t pid;
    int i;

    if (pipe(pfd) == -1) {
        perror("controller: pipe");
        return -1;
    }
    c->wfd = pfd[1];

    /* Block every control signal BEFORE forking so that no child can be
     * killed by a signal that arrives before its handlers are installed. */
    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    sigaddset(&block, SIGUSR2);
    sigaddset(&block, SIGHUP);
    sigaddset(&block, SIGTERM);
    sigaddset(&block, SIGINT);
    if (sigprocmask(SIG_BLOCK, &block, &old) == -1) {
        perror("controller: sigprocmask");
        close(pfd[0]);
        return -1;
    }
    sigemptyset(&empty);

    /* ---- monitor ---- */
    fflush(NULL);
    pid = fork();
    if (pid == -1) {
        perror("controller: fork(monitor)");
        close(pfd[0]);
        return -1;
    }
    if (pid == 0) {
        close(pfd[1]);
        if (sigprocmask(SIG_SETMASK, &old, NULL) == -1)
            _exit(1);
        monitor_run(pfd[0], c->cfg);
    }
    c->monitor_pid = pid;
    close(pfd[0]);                       /* parent never reads the pipe */

    /* ---- four light processes ---- */
    for (i = 0; i < NUM_LIGHTS; i++) {
        fflush(NULL);
        pid = fork();
        if (pid == -1) {
            perror("controller: fork(light)");
            return -1;
        }
        if (pid == 0)
            light_run(i, pfd[1], &empty);        /* never returns */
        c->light_pid[i] = pid;
        c->state[i] = STATE_RED;                 /* lights start RED */
    }

    /* ---- optional event generator ---- */
    if (c->cfg->demo) {
        fflush(NULL);
        pid = fork();
        if (pid == -1) {
            perror("controller: fork(demo)");
            return -1;
        }
        if (pid == 0) {
            close(pfd[1]);
            if (sigprocmask(SIG_SETMASK, &old, NULL) == -1)
                _exit(1);
            demo_run();
        }
        c->demo_pid = pid;
    }

    /* ---- controller's own signal handlers ---- */
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_signal;               /* no SA_RESTART on purpose */
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT,  &sa, NULL) == -1 ||
        sigaction(SIGTERM, &sa, NULL) == -1 ||
        sigaction(SIGUSR1, &sa, NULL) == -1 ||
        sigaction(SIGUSR2, &sa, NULL) == -1) {
        perror("controller: sigaction");
        return -1;
    }
    if (sigprocmask(SIG_SETMASK, &old, NULL) == -1) {
        perror("controller: sigprocmask");
        return -1;
    }
    return 0;
}

static void describe_status(int status, char *out, size_t n)
{
    if (WIFEXITED(status))
        snprintf(out, n, "exited, status %d", WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        snprintf(out, n, "killed by signal %d", WTERMSIG(status));
    else
        snprintf(out, n, "ended (raw status %d)", status);
}

/* Wait for 'pid' (retrying on EINTR) and report how it ended. */
static void reap(ctrl_t *c, pid_t pid, const char *name, int notify)
{
    int status = 0;
    pid_t r;
    char how[48];

    if (pid <= 0)
        return;
    do {
        r = waitpid(pid, &status, 0);
    } while (r == -1 && errno == EINTR);

    if (r == -1) {
        perror("controller: waitpid");
        return;
    }
    describe_status(status, how, sizeof how);
    if (notify)
        ctl_event(c, EV_MSG, 0, "%s (pid %d) %s", name, (int)pid, how);
}

static void shutdown_all(ctrl_t *c)
{
    int i;

    ctl_event(c, EV_MSG, 0, "Shutting down: terminating child processes");

    for (i = 0; i < NUM_LIGHTS; i++)
        if (c->light_pid[i] > 0)
            kill(c->light_pid[i], SIGTERM);
    if (c->demo_pid > 0)
        kill(c->demo_pid, SIGTERM);

    for (i = 0; i < NUM_LIGHTS; i++)
        reap(c, c->light_pid[i], light_name(i), 1);
    reap(c, c->demo_pid, "demo generator", 1);

    /* Closing the last write end makes the monitor see EOF and exit. */
    if (c->wfd != -1) {
        close(c->wfd);
        c->wfd = -1;
    }
    reap(c, c->monitor_pid, "monitor", 0);
}

static void print_summary(const ctrl_t *c)
{
    printf("\n=== Simulation summary ===\n");
    printf("Cycles completed     : %u\n", c->cycles);
    printf("Emergency overrides  : %u\n", c->emergencies);
    printf("Pedestrian crossings : %u\n", c->pedestrians);
    printf("Light state changes  : %u\n", c->changes);
    printf("Run time             : %ld s\n", (long)(time(NULL) - c->start));
    printf("Log file             : %s\n", c->cfg->logfile);
}

int controller_run(const config_t *cfg)
{
    ctrl_t c;
    struct sigaction ign;
    int rc = EXIT_SUCCESS;

    memset(&c, 0, sizeof c);
    c.cfg = cfg;
    c.wfd = -1;
    c.start = time(NULL);

    /* A dead monitor must give EPIPE, not kill us with SIGPIPE. */
    memset(&ign, 0, sizeof ign);
    ign.sa_handler = SIG_IGN;
    sigemptyset(&ign.sa_mask);
    if (sigaction(SIGPIPE, &ign, NULL) == -1)
        die("sigaction(SIGPIPE)");

    if (spawn_all(&c) == -1) {
        rc = EXIT_FAILURE;
    } else {
        main_loop(&c);
    }

    shutdown_all(&c);
    print_summary(&c);
    return rc;
}
