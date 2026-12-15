<div align="center">

### VISVESVARAYA TECHNOLOGICAL UNIVERSITY
**BELAGAVI – 590018**

**Micro Project Report on**

# “Traffic Signal Simulation Using Unix Processes”

**Submitted By:**

| NAME | USN |
|---|---|
| Miss. ____________________ | 2HN24CS___ |
| Miss. ____________________ | 2HN24CS___ |
| Mr. ____________________ | 2HN24CS___ |
| Mr. ____________________ | 2HN24CS___ |

**Under the guidance of**
**Prof. Shruti Kumbar**
Department of Computer Science and Engineering

**S.J.P.N Trust’s**
**HIRASUGAR INSTITUTE OF TECHNOLOGY, NIDASOSHI – 591236**
*Inculcating Values, Promoting Prosperity*
Approved by AICTE, Recognized by Govt. of Karnataka, Affiliated to VTU Belagavi.
Recognized under 2(f) & 12B of UGC Act, 1956 · Accredited at “A+” Grade by NAAC
**Academic Year 2026–2027**

</div>

---

<div align="center">

**S.J.P.N Trust’s**
**HIRASUGAR INSTITUTE OF TECHNOLOGY, NIDASOSHI – 591236**
*Inculcating Values, Promoting Prosperity*
Approved by AICTE, Recognized by Govt. of Karnataka, Affiliated to VTU Belagavi.
Recognized under 2(f) & 12B of UGC Act, 1956 · Accredited at “A+” Grade by NAAC
**Academic Year 2026–2027**

**Department of Computer Science and Engineering**

## Certificate

</div>

This is to certify that the project entitled, **“Traffic Signal Simulation Using Unix Processes”** is a bonafide record of the work carried out by **Miss./Mr. ____________________ (2HN24CS___)**, **Miss./Mr. ____________________ (2HN24CS___)**, **Mr. ____________________ (2HN24CS___)**, and **Mr. ____________________ (2HN24CS___)** who have satisfactorily completed and demonstrated the Micro Project of **UNIX SYSTEM PROGRAMMING** in Computer Science and Engineering of **Visvesvaraya Technological University, Belagavi** during the academic year **2026–2027**.

The report and demonstration have been reviewed and approved.

<br>

| Guide | H.O.D. | Principal |
|---|---|---|
| **Prof. Shruti Kumbar** | **Dr. S. V. Manjaragi** | **Dr. S. C. Kamate** |

---

# TABLE OF CONTENTS

| S. No. | TABLE OF CONTENTS | Page No. |
|---:|---|---|
| 1 | Introduction | |
| 2 | Problem statement | |
| 3 | Objectives | |
| 4 | Scope of the project | |
| 5 | Proposed system and methodology | |
| 6 | System requirements | |
| 7 | Expected outcomes | |
| 8 | Application | |
| | Conclusion | |
| | Reference | |

---

# 1. INTRODUCTION

A traffic signal intersection coordinates multiple traffic directions safely by switching lights through well-defined timing phases while responding immediately to exceptional events such as emergency vehicles and pedestrian crossing requests. In real embedded traffic control hardware, individual signal heads act as independent units governed by a central controller over electrical control lines rather than sharing memory variables inside a single loop.

This micro project, **“Traffic Signal Simulation Using Unix Processes” (Topic #20)**, models a four-way intersection (**North, South, East, and West**) using genuine Unix operating system processes written in the C language for an Ubuntu Linux / Unix environment. Each traffic light runs as its own separate OS process created via `fork()`, maintaining its own PID, memory space, and signal handlers.

The parent **controller** process orchestrates the timing plan (`NS GREEN -> NS YELLOW -> ALL RED -> EW GREEN -> EW YELLOW -> ALL RED`) and commands each light exclusively through asynchronous **Unix signals** (`SIGUSR1`, `SIGUSR2`, `SIGHUP`, and `SIGTERM`). Whenever a light changes state or the controller advances a phase, fixed-size event records are sent through an **unnamed pipe** (`pipe()`) to a dedicated **monitor** process, which renders a live ANSI colour terminal display and appends time-stamped entries to a persistent log file.

The project demonstrates fundamental Unix system programming concepts including process creation (`fork()`), process synchronization and termination (`waitpid()`), reliable POSIX signal handling (`sigaction()`, `sigprocmask()`, `sigsuspend()`, `kill()`), inter-process communication (`pipe()`, `read()`, `write()`), low-level file descriptors (`open()`, `close()`), and automated verification with GCC, GNU Make, and Bash.

---

# 2. PROBLEM STATEMENT

Simulating a multi-way traffic controller inside a single-process program using plain state variables fails to demonstrate operating system process isolation, asynchronous signal delivery, and inter-process communication. Furthermore, naive multi-process implementations commonly suffer from four critical systems-programming bugs:

1. **Startup race conditions:** If a parent process sends a signal before a newly forked child installs its signal handler, the default disposition of `SIGUSR1` or `SIGUSR2` terminates the child immediately.
2. **Lost wake-ups and unsafe handlers:** Calling non-async-signal-safe functions like `printf()` inside handlers or checking a flag before `pause()` can corrupt output or hang indefinitely.
3. **Interleaved IPC output:** Multiple concurrent processes writing variable-length text lines to a shared pipe can produce garbled, unreadable log records.
4. **Conflicting greens and zombie processes:** Improper phase transitions can allow perpendicular axes to be green simultaneously, and improper shutdown leaves orphaned or zombie child processes behind.

The problem addressed by this project is to design and implement a robust, race-free, multi-process Unix traffic signal simulator in C where a controller supervises four independent light processes, a dedicated monitor/logger process, and an optional scripted traffic generator, guaranteeing mutual-exclusion safety between North–South and East–West axes and clean process reaping upon termination.

---

# 3. OBJECTIVES

* To model a four-way intersection (North, South, East, West) using real Unix child processes created with `fork()`.
* To implement race-free process startup and reliable signal handling using `sigprocmask()`, `sigaction()`, and `sigsuspend()`.
* To control traffic light state transitions solely via Unix signals (`SIGUSR1`, `SIGUSR2`, `SIGHUP`, `SIGTERM`) and support live external overrides (`SIGUSR1` for emergency vehicles, `SIGUSR2` for pedestrian crossings).
* To implement safe, non-interleaved inter-process communication using an unnamed `pipe()` with fixed-size event records smaller than `PIPE_BUF`.
* To enforce an all-red clearance interval between perpendicular axes so North–South and East–West lights are never green or yellow simultaneously.
* To build a dedicated monitor process that draws a live ANSI terminal display using `isatty()` and records time-stamped logs via `open()`, `write()`, and `close()`.
* To guarantee zero zombie or leftover processes on `SIGINT`/`SIGTERM` shutdown using `waitpid()` and pipe EOF, verified by an automated Bash test suite.

---

# 4. SCOPE OF THE PROJECT

The project implements a complete, terminal-based multi-process traffic intersection simulator for Unix/Linux systems. It is suitable for demonstrating OS process management, POSIX signals, pipe-based IPC, and automated safety testing in a Unix System Programming laboratory.

**Included features:**

* **Multi-process architecture:** 1 controller (parent), 4 light processes (North, South, East, West), 1 monitor/logger process, and an optional demo event-generator process (`-d`).
* **Configurable CLI timing & options:** Custom green (`-g`), yellow (`-y`), all-red clearance (`-r`), emergency (`-e`), pedestrian (`-p`), cycle count (`-c`), custom log path (`-l`), demo mode (`-d`), plain-text output (`-n`), and help (`-h`) parsed via `getopt()`.
* **Live signal overrides:** Sending `SIGUSR1` to the controller immediately triggers an all-red emergency override and then restarts the interrupted axis safely; sending `SIGUSR2` schedules an all-red `PEDESTRIAN WALK` phase after the current axis finishes.
* **Dual output modes:** Colour ANSI intersection view when writing to a terminal (`isatty()`), or plain-text event lines when `-n` is specified or stdout is redirected.
* **Persistent logging & automated testing:** Time-stamped log file (`traffic_signal.log` by default) and 23 automated checks in `tests/run_tests.sh` validating normal cycles, safety invariants, signal overrides, clean shutdown, and invalid argument rejection.

**Limitations and possible extensions:**

* Models a single four-way intersection with paired North–South and East–West axes rather than a multi-intersection city grid.
* Supports straight-through phases without dedicated left-turn arrow phases.
* External traffic triggers arrive via Unix signals (`SIGUSR1`/`SIGUSR2`) or the scripted demo generator rather than real hardware GPIO sensors or network sockets.
* Future extensions can add named pipes (`FIFO`) or sockets for interactive sensor commands, multi-intersection coordination, and turn-lane state machines.

---

# 5. PROPOSED SYSTEM AND METHODOLOGY

The proposed system is divided into modular C components structured around the 4-member team work split (with 5 functional modules across `src/`):

* **Module 1 — Controller (`src/controller.c`, `src/controller.h`):** Creates the unnamed pipe, blocks control signals before `fork()` to avoid startup races, spawns the monitor, four lights, and optional demo process, runs the one-second `nanosleep()` timing loop (`NS GREEN -> NS YELLOW -> ALL RED -> EW GREEN -> EW YELLOW -> ALL RED`), handles asynchronous `SIGUSR1`/`SIGUSR2`/`SIGINT`/`SIGTERM` flags, and performs graceful child termination and `waitpid()` reaping.
* **Module 2 — Light Process (`src/light.c`, `src/light.h`):** Runs in four separate processes (`NORTH`, `SOUTH`, `EAST`, `WEST`). Ignores `SIGINT` and `SIGPIPE`, installs async-signal-safe handlers (`volatile sig_atomic_t`) via `sigaction()`, sleeps atomically inside `sigsuspend()`, reports each colour transition over the pipe, and exits with `_exit(0)`.
* **Module 3 — Monitor & Logger (`src/monitor.c`, `src/monitor.h`):** Acts as the sole reader on the pipe (`event_recv()`). Ignores `SIGINT` and `SIGPIPE` so it terminates only when all writers close the pipe (EOF). Opens the log file with `open(..., O_WRONLY | O_CREAT | O_APPEND, 0644)`, writes formatted timestamps via `localtime_r()`/`strftime()`, and renders either a live ANSI screen or plain text based on `isatty()`.
* **Module 4 — Event Protocol, Demo Generator, CLI & Tests (`src/events.c/.h`, `src/common.c/.h`, `src/demo.c/.h`, `src/main.c`, `tests/run_tests.sh`):** Defines the fixed-size `event_t` record (`< PIPE_BUF`) for atomic pipe writes, parses CLI arguments via `getopt()`/`strtol()`, implements the optional `-d` demo traffic generator using `sleep()` and `kill(getppid(), ...)`, and provides 23 automated verification checks.

**Process Architecture:**

```text
                 controller (parent)  <-- SIGUSR1 / SIGUSR2 / SIGINT / SIGTERM
                 timing plan, kill()
        +-------------+-------------+-------------+-------------+
        |             |             |             |             |
   light NORTH   light SOUTH   light EAST    light WEST      demo (-d)
   sigsuspend()  sigsuspend()  sigsuspend()  sigsuspend()    kill(parent)
        \             \            /             /
         '-------------'-----------'-------------'---- events via pipe ---->
                                                              monitor
                                               colour display + log file
```

**Working methodology:**

1. `main()` parses command-line options with `getopt()`, populates `config_t`, and calls `controller_run(&cfg)`.
2. The controller ignores `SIGPIPE` (so a closed monitor causes `EPIPE` rather than crashing), creates an unnamed pipe (`pipe(pfd)`), and blocks `SIGUSR1`, `SIGUSR2`, `SIGHUP`, `SIGTERM`, and `SIGINT` using `sigprocmask(SIG_BLOCK, ...)`.
3. The controller flushes stdio buffers (`fflush(NULL)`), forks the **monitor** process (which closes the write end and enters `monitor_run()`), forks the **four light processes** (each inheriting the write end and waiting inside `light_run()`), and optionally forks the **demo generator** (`demo_run()`).
4. Each light installs its signal handlers (`SIGUSR1` = GREEN, `SIGUSR2` = YELLOW, `SIGHUP` = RED, `SIGTERM` = exit), ignores `SIGINT`, sends a `"ready"` event (`STATE_RED`), and waits in `sigsuspend()`.
5. The controller closes the read end of the pipe, installs its own handlers (without `SA_RESTART`), restores its signal mask, and executes the timing plan in `main_loop()`.
6. On every phase transition, the controller signals the relevant axis lights with `kill()` and emits `EV_PHASE` / `EV_TICK` events to the monitor.
7. If `SIGUSR1` (emergency) arrives, `sleep_one_second()` wakes immediately from `nanosleep()` (`EINTR`), `do_emergency()` sets all lights `RED` for `-e` seconds, and then the interrupted axis restarts safely from `GREEN`.
8. If `SIGUSR2` (pedestrian) arrives, `do_pedestrian()` executes a `PEDESTRIAN WALK` all-red interval for `-p` seconds at the end of the current axis while all lights are already `RED`.
9. On cycle completion (`-c N`), `SIGINT` (`Ctrl-C`), or `SIGTERM`, `shutdown_all()` sends `SIGTERM` to all lights (and demo), reaps every child with `waitpid()` (retrying on `EINTR`), closes the final pipe write descriptor so the monitor reads EOF and exits cleanly, reaps the monitor, and prints the simulation summary.

**Algorithm:**

1. Start and parse CLI options (`-g`, `-y`, `-r`, `-e`, `-p`, `-c`, `-l`, `-d`, `-n`, `-h`).
2. Ignore `SIGPIPE` in the controller and create an unnamed pipe `pfd[2]`.
3. Block `SIGUSR1`, `SIGUSR2`, `SIGHUP`, `SIGTERM`, and `SIGINT` via `sigprocmask()`.
4. Fork the monitor process (`monitor_run(pfd[0], cfg)`), closing `pfd[1]` in the monitor and `pfd[0]` in the parent.
5. Fork the four light processes (`NORTH`, `SOUTH`, `EAST`, `WEST`), each running `light_run()`, installing handlers, reporting `STATE_RED`, and blocking inside `sigsuspend()`.
6. If `-d` is enabled, fork `demo_run()` to send periodic `SIGUSR2` and `SIGUSR1` signals to the parent.
7. Install the controller's signal handlers (without `SA_RESTART`) and unblock the signal mask.
8. Loop while not stopped (and cycles < `-c`, if `-c > 0`):
   * Run `AXIS_NS`: `NS GREEN` (`-g` s) -> `NS YELLOW` (`-y` s) -> `ALL RED` (`-r` s).
   * If `g_emerg` triggers, turn all lights `RED` for `-e` s, then restart the interrupted axis from `GREEN`.
   * If `g_ped` is pending at axis end, hold all lights `RED` (`PEDESTRIAN WALK`) for `-p` s.
   * Run `AXIS_EW`: `EW GREEN` (`-g` s) -> `EW YELLOW` (`-y` s) -> `ALL RED` (`-r` s), checking `g_emerg` and `g_ped` identically.
9. On stop, send `SIGTERM` to all lights and the demo process, reap them with `waitpid()`, close `pfd[1]` so the monitor reaches EOF and exits, and reap the monitor.
10. Print the simulation summary and exit with status `0`.

---

### C Implementation

#### Build Configuration (`Makefile`)

```makefile
# Traffic Signal Simulation Using Unix Processes (Topic #20)
CC      = gcc
CFLAGS  = -Wall -Wextra -std=gnu11 -g -O2
TARGET  = traffic_signal
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=build/%.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

build/%.o: src/%.c $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) -c -o $@ $<

build:
	mkdir -p build

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) -d

test: $(TARGET)
	bash tests/run_tests.sh

clean:
	rm -rf build $(TARGET) *.log

.PHONY: all run demo test clean
```

#### Shared Definitions (`src/common.h` and `src/common.c`)

```c
/* src/common.h */
#ifndef COMMON_H
#define COMMON_H

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define NUM_LIGHTS 4

/* Light (and therefore child process) identifiers. */
enum { LIGHT_NORTH = 0, LIGHT_SOUTH = 1, LIGHT_EAST = 2, LIGHT_WEST = 3 };

/* The two axes of the intersection: North+South and East+West. */
enum { AXIS_NS = 0, AXIS_EW = 1, NUM_AXES = 2 };

typedef enum { STATE_RED = 0, STATE_YELLOW = 1, STATE_GREEN = 2 } light_state_t;

/* Run-time configuration filled in by main() from the command line. */
typedef struct {
    int green_secs;      /* duration of a GREEN phase               */
    int yellow_secs;     /* duration of a YELLOW phase              */
    int allred_secs;     /* all-red clearance interval              */
    int emergency_secs;  /* how long an emergency override holds    */
    int ped_secs;        /* how long a pedestrian crossing lasts    */
    int cycles;          /* number of full cycles (0 = run forever) */
    int demo;            /* 1 = start the event generator process   */
    int plain;           /* 1 = plain text output (no ANSI screen)  */
    const char *logfile; /* path of the log file                    */
} config_t;

const char *light_name(int id);
const char *state_name(int state);

/* Print "msg: strerror(errno)" and exit(EXIT_FAILURE). */
void die(const char *msg);

#endif /* COMMON_H */
```

```c
/* src/common.c */
#include "common.h"

const char *light_name(int id)
{
    static const char *names[NUM_LIGHTS] = { "NORTH", "SOUTH", "EAST", "WEST" };
    return (id >= 0 && id < NUM_LIGHTS) ? names[id] : "?";
}

const char *state_name(int state)
{
    switch (state) {
    case STATE_RED:    return "RED";
    case STATE_YELLOW: return "YELLOW";
    case STATE_GREEN:  return "GREEN";
    default:           return "?";
    }
}

void die(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}
```

#### Event Protocol (`src/events.h` and `src/events.c`)

```c
/* src/events.h */
#ifndef EVENTS_H
#define EVENTS_H

#include "common.h"

typedef enum {
    EV_LIGHT = 1, /* a light changed state (sent by a light process)  */
    EV_MSG   = 2, /* informational message (sent by the controller)   */
    EV_TICK  = 3, /* one-second countdown tick (display only)         */
    EV_PHASE = 4  /* a new phase started (sent by the controller)     */
} ev_type_t;

typedef struct {
    int    type;     /* ev_type_t                                      */
    int    id;       /* light id for EV_LIGHT, -1 otherwise            */
    int    state;    /* light_state_t for EV_LIGHT                     */
    int    value;    /* seconds remaining for EV_TICK                  */
    pid_t  pid;      /* pid of the sender                              */
    time_t ts;       /* time the event was created                     */
    char   text[64]; /* human readable text / phase label              */
} event_t;

void event_fill(event_t *ev, int type, int id, int state, int value,
                const char *text);

/* 0 on success, -1 on error (errno set). */
int  event_send(int fd, const event_t *ev);

/* 1 = event read, 0 = clean EOF (all writers closed), -1 = error. */
int  event_recv(int fd, event_t *ev);

#endif /* EVENTS_H */
```

```c
/* src/events.c */
#include "events.h"

void event_fill(event_t *ev, int type, int id, int state, int value,
                const char *text)
{
    memset(ev, 0, sizeof *ev);
    ev->type  = type;
    ev->id    = id;
    ev->state = state;
    ev->value = value;
    ev->pid   = getpid();
    ev->ts    = time(NULL);
    if (text != NULL)
        snprintf(ev->text, sizeof ev->text, "%s", text);
}

int event_send(int fd, const event_t *ev)
{
    ssize_t n;

    do {
        n = write(fd, ev, sizeof *ev);
    } while (n == -1 && errno == EINTR);

    if (n == -1)
        return -1;
    if ((size_t)n != sizeof *ev) {
        errno = EIO;
        return -1;
    }
    return 0;
}

int event_recv(int fd, event_t *ev)
{
    char  *p    = (char *)ev;
    size_t have = 0;

    while (have < sizeof *ev) {
        ssize_t n = read(fd, p + have, sizeof *ev - have);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)                 /* EOF */
            return (have == 0) ? 0 : -1;
        have += (size_t)n;
    }
    return 1;
}
```

#### Light Process (`src/light.h` and `src/light.c`)

```c
/* src/light.h */
#ifndef LIGHT_H
#define LIGHT_H

#include <signal.h>

void light_run(int id, int pipe_wfd, const sigset_t *wait_mask);

#endif /* LIGHT_H */
```

```c
/* src/light.c */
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
```

#### Monitor and Logger (`src/monitor.h` and `src/monitor.c`)

```c
/* src/monitor.h */
#ifndef MONITOR_H
#define MONITOR_H

#include "common.h"

void monitor_run(int pipe_rfd, const config_t *cfg);

#endif /* MONITOR_H */
```

```c
/* src/monitor.c */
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
```

#### Controller (`src/controller.h` and `src/controller.c`)

```c
/* src/controller.h */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "common.h"

int controller_run(const config_t *cfg);

#endif /* CONTROLLER_H */
```

```c
/* src/controller.c */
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
```

#### Demo Generator & Main Entry Point (`src/demo.h`, `src/demo.c`, and `src/main.c`)

```c
/* src/demo.h */
#ifndef DEMO_H
#define DEMO_H

void demo_run(void);

#endif /* DEMO_H */
```

```c
/* src/demo.c */
#include "demo.h"
#include "common.h"

#include <signal.h>

void demo_run(void)
{
    static const struct { unsigned delay; int sig; } script[] = {
        {  7, SIGUSR2 },   /* pedestrian presses the button      */
        {  9, SIGUSR1 },   /* ambulance approaches               */
        { 12, SIGUSR2 },   /* another pedestrian                 */
        { 15, SIGUSR1 },   /* fire engine                        */
    };
    struct sigaction sa;
    pid_t parent = getppid();
    size_t i;

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("demo: sigaction");
        _exit(1);
    }

    for (;;) {
        for (i = 0; i < sizeof script / sizeof script[0]; i++) {
            unsigned left = script[i].delay;

            while (left > 0)
                left = sleep(left);     /* resumes if interrupted */

            if (getppid() != parent || kill(parent, script[i].sig) == -1)
                _exit(0);               /* controller is gone */
        }
    }
}
```

```c
/* src/main.c */
#include "common.h"
#include "controller.h"

#include <limits.h>

static void usage(const char *prog)
{
    fprintf(stderr,
"Usage: %s [options]\n"
"  -g SECS   green phase length            (default 6)\n"
"  -y SECS   yellow phase length           (default 2)\n"
"  -r SECS   all-red clearance interval    (default 1)\n"
"  -e SECS   emergency override length     (default 5)\n"
"  -p SECS   pedestrian crossing length    (default 5)\n"
"  -c N      stop after N full cycles      (default 0 = run until Ctrl-C)\n"
"  -l FILE   log file                      (default traffic_signal.log)\n"
"  -d        demo mode: scripted pedestrians and emergency vehicles\n"
"  -n        plain text output (no ANSI screen redraw)\n"
"  -h        show this help\n"
"\n"
"While running, from another terminal:\n"
"  kill -USR1 <controller pid>   emergency vehicle\n"
"  kill -USR2 <controller pid>   pedestrian request\n"
"  kill -INT  <controller pid>   graceful shutdown (same as Ctrl-C)\n",
            prog);
}

static int parse_int(const char *s, int min, int max, const char *what)
{
    char *end;
    long v;

    errno = 0;
    v = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || v < min || v > max) {
        fprintf(stderr, "Invalid value '%s' for %s (allowed %d..%d)\n",
                s, what, min, max);
        exit(EXIT_FAILURE);
    }
    return (int)v;
}

int main(int argc, char *argv[])
{
    config_t cfg = {
        .green_secs = 6, .yellow_secs = 2, .allred_secs = 1,
        .emergency_secs = 5, .ped_secs = 5, .cycles = 0,
        .demo = 0, .plain = 0, .logfile = "traffic_signal.log"
    };
    int opt;

    while ((opt = getopt(argc, argv, "g:y:r:e:p:c:l:dnh")) != -1) {
        switch (opt) {
        case 'g': cfg.green_secs     = parse_int(optarg, 1, 3600, "-g"); break;
        case 'y': cfg.yellow_secs    = parse_int(optarg, 1, 3600, "-y"); break;
        case 'r': cfg.allred_secs    = parse_int(optarg, 1, 3600, "-r"); break;
        case 'e': cfg.emergency_secs = parse_int(optarg, 1, 3600, "-e"); break;
        case 'p': cfg.ped_secs       = parse_int(optarg, 1, 3600, "-p"); break;
        case 'c': cfg.cycles         = parse_int(optarg, 0, INT_MAX, "-c"); break;
        case 'l': cfg.logfile        = optarg; break;
        case 'd': cfg.demo           = 1; break;
        case 'n': cfg.plain          = 1; break;
        case 'h': usage(argv[0]); return EXIT_SUCCESS;
        default:  usage(argv[0]); return EXIT_FAILURE;
        }
    }
    if (optind < argc) {
        fprintf(stderr, "Unexpected argument: %s\n", argv[optind]);
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    return controller_run(&cfg);
}
```

---

### Compilation and Execution in Ubuntu / Unix Terminal

```bash
# 1. Build using Makefile (or compile directly with gcc)
make
# Equivalent direct gcc command:
# gcc -Wall -Wextra -std=gnu11 -g -O2 src/*.c -o traffic_signal

# 2. Run in interactive colour display mode (press Ctrl-C to stop)
./traffic_signal -g 4 -y 2 -r 1

# 3. Run in demo mode (scripted pedestrian and emergency events)
./traffic_signal -d

# 4. Run in plain-text mode for 1 cycle
./traffic_signal -g 2 -y 1 -r 1 -c 1 -n

# 5. Send asynchronous signals from a second terminal
kill -USR1 <controller_pid>   # Emergency vehicle override (all RED for -e seconds)
kill -USR2 <controller_pid>   # Pedestrian crossing request (all-red WALK for -p seconds)
kill -INT  <controller_pid>   # Graceful shutdown (same as Ctrl-C)

# 6. Run automated verification suite (23 checks)
make test
```

**Sample plain-text / log output format (`traffic_signal.log`):**

```text
===== session started YYYY-MM-DD HH:MM:SS =====
[HH:MM:SS] NORTH light (pid <pid>) -> RED ready
[HH:MM:SS] SOUTH light (pid <pid>) -> RED ready
[HH:MM:SS] EAST light (pid <pid>) -> RED ready
[HH:MM:SS] WEST light (pid <pid>) -> RED ready
[HH:MM:SS] Controller started (pid <pid>)
[HH:MM:SS] PHASE: NS GREEN
[HH:MM:SS] NORTH light (pid <pid>) -> GREEN
[HH:MM:SS] SOUTH light (pid <pid>) -> GREEN
[HH:MM:SS] PHASE: NS YELLOW
[HH:MM:SS] NORTH light (pid <pid>) -> YELLOW
[HH:MM:SS] SOUTH light (pid <pid>) -> YELLOW
[HH:MM:SS] PHASE: ALL RED (clearance)
[HH:MM:SS] NORTH light (pid <pid>) -> RED
[HH:MM:SS] SOUTH light (pid <pid>) -> RED
[HH:MM:SS] PHASE: EW GREEN
[HH:MM:SS] EAST light (pid <pid>) -> GREEN
[HH:MM:SS] WEST light (pid <pid>) -> GREEN
...
[HH:MM:SS] Shutting down: terminating child processes
[HH:MM:SS] NORTH (pid <pid>) exited, status 0
[HH:MM:SS] SOUTH (pid <pid>) exited, status 0
[HH:MM:SS] EAST (pid <pid>) exited, status 0
[HH:MM:SS] WEST (pid <pid>) exited, status 0
===== session ended =====
```

**Expected shutdown summary printed by controller:**

```text
=== Simulation summary ===
Cycles completed     : 1
Emergency overrides  : 0
Pedestrian crossings : 0
Light state changes  : 12
Run time             : 18 s
Log file             : traffic_signal.log
```

---

# 6. SYSTEM REQUIREMENTS

**Hardware requirements:**

* Computer or laptop with a standard x86_64 or ARM64 processor.
* Minimum 2 GB RAM recommended.
* At least 100 MB of free disk space.

**Software requirements:**

* Operating system: Ubuntu Linux (or another POSIX/Unix-like OS such as macOS).
* Programming language: C (`-std=gnu11`).
* Compiler and build tool: GCC (`gcc`) and GNU Make (`make`).
* Shell environment: Bash (`tests/run_tests.sh`) and AWK (`awk`) for automated verification.
* Text editor: Visual Studio Code, Vim, Nano, or any suitable editor.
* Terminal: Ubuntu/Unix terminal emulator supporting ANSI escape sequences (optional `-n` plain mode supported for non-TTY output).

---

# 7. EXPECTED OUTCOMES

* The controller successfully spawns one monitor process, four distinct traffic light processes (with separate PIDs), and an optional demo generator using `fork()`.
* Control signals are blocked before `fork()` via `sigprocmask()`, preventing child termination before signal handlers are installed.
* Each light transitions only upon receiving `SIGUSR1` (GREEN), `SIGUSR2` (YELLOW), `SIGHUP` (RED), or `SIGTERM` (exit), sleeping safely via `sigsuspend()`.
* Fixed-size `event_t` messages are transmitted atomically through the unnamed pipe without interleaving and rendered/logged by the monitor.
* North–South and East–West lights are never GREEN or YELLOW at the same time; an all-red clearance period always separates them.
* Asynchronous `SIGUSR1` (emergency override) and `SIGUSR2` (pedestrian request) signals work reliably at runtime without leaving orphaned or zombie processes.
* Running `make test` executes 7 test scenarios (23 checks) covering normal cycling, the AWK safety invariant, `SIGUSR1`/`SIGUSR2` overrides, `SIGINT`/`SIGTERM` clean shutdown, and invalid argument rejection.

**Expected result:** Running `./traffic_signal -g 4 -y 2 -r 1` displays the live 4-way intersection with countdown ticks and PIDs, responds immediately to `kill -USR1` and `kill -USR2`, logs every transition with timestamps to `traffic_signal.log`, reaps all children cleanly (`exited, status 0`) on `Ctrl-C`, and passes all 23 checks in `make test`.

---

# 8. APPLICATION

* Models real-world urban four-way traffic signal controllers with isolated device processes and strict fail-safe clearance intervals.
* Demonstrates priority preemption mechanisms used in intelligent transportation systems (ITS) for emergency vehicles (ambulances, fire engines) and pedestrian crosswalks.
* Serves as a practical reference for Unix systems programming concepts: process lifecycle (`fork()`, `waitpid()`, `_exit()`), POSIX signals (`sigaction()`, `sigprocmask()`, `sigsuspend()`, `kill()`), and atomic pipe IPC (`pipe()`, `PIPE_BUF`).
* Provides a clean educational foundation that can be extended to networked multi-intersection synchronization or sensor-driven adaptive traffic timing.

---

# CONCLUSION

This micro project demonstrates the design and implementation of a multi-process **Traffic Signal Simulation** using the C programming language in an Ubuntu Linux / Unix environment. By assigning each traffic light and the display monitor to independent OS processes, coordinating state changes purely through POSIX signals, and reporting events atomically over an unnamed pipe, the system models realistic hardware separation while enforcing strict intersection safety.

Race conditions during startup are eliminated using `sigprocmask()` before `fork()` and `sigsuspend()` inside child loops, while clean shutdown is guaranteed using `SIGTERM`, `waitpid()`, and pipe EOF detection so zero zombie processes remain. Automated verification via `tests/run_tests.sh` validates safety invariants, asynchronous overrides, and error handling across 23 checks. Future enhancements may include turn-lane signal phases, multi-intersection coordination, and socket- or FIFO-based external sensor inputs.

---

# REFERENCE

* W. Richard Stevens and Stephen A. Rago, *Advanced Programming in the UNIX Environment*, 3rd Edition, Addison-Wesley.
* Unix System Programming course notes and laboratory material (VTU Computer Science and Engineering).
* GCC Documentation: https://gcc.gnu.org/
* Linux Manual Pages (`fork(2)`, `pipe(2)`, `sigaction(2)`, `sigprocmask(2)`, `sigsuspend(2)`, `waitpid(2)`, `kill(2)`): https://man7.org/linux/man-pages/
