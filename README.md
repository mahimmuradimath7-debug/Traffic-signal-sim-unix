# Traffic Signal Simulation Using Unix Processes

**Unix System Programming – Macro Project, Topic #20**
Platform: Ubuntu Linux · Language: C (`gcc -Wall -Wextra`, builds with zero warnings)

A four-way intersection (North, South, East, West) is simulated with real Unix
processes. Each traffic light is its **own process** that changes colour only
when the controller sends it a **signal**. A monitor process receives every
state change through a **pipe**, draws a live colour display and writes a
time-stamped **log file**.

## Quick start

```bash
sudo apt install build-essential      # only if gcc/make are missing
make                                  # build
./traffic_signal -d                   # run with scripted pedestrians + emergency vehicles
make test                             # run the automated tests (about 1 minute)
```

Stop with **Ctrl-C** (graceful shutdown: all child processes are terminated and reaped).

## Screenshots

### Live colour display (`./traffic_signal -d`)

| North–South Green | North–South Yellow |
| :---: | :---: |
| ![Live ANSI display — NS Green](docs/screenshots/live-ns-green.png) | ![Live ANSI display — NS Yellow](docs/screenshots/live-ns-yellow.png) |

| Pedestrian Crossing (`SIGUSR2`) | Emergency Override (`SIGUSR1`) |
| :---: | :---: |
| ![Live ANSI display — Pedestrian Walk](docs/screenshots/live-pedestrian-walk.png) | ![Live ANSI display — Emergency Override](docs/screenshots/live-emergency-override.png) |

### Plain-text event log & shutdown summary (`-n`)

![Plain-text event log and graceful shutdown summary](docs/screenshots/plain-mode-summary.png)

## Command-line options

| Option | Meaning | Default |
|-------:|---------|:-------:|
| `-g N` | green phase length (seconds) | 6 |
| `-y N` | yellow phase length | 2 |
| `-r N` | all-red clearance interval | 1 |
| `-e N` | emergency override length | 5 |
| `-p N` | pedestrian crossing length | 5 |
| `-c N` | stop after N full cycles (0 = until Ctrl-C) | 0 |
| `-l FILE` | log file | `traffic_signal.log` |
| `-d` | demo mode: scripted pedestrians and emergency vehicles | off |
| `-n` | plain text output instead of the colour screen | auto |
| `-h` | help | |

## Controlling it while it runs (second terminal)

The controller PID is shown on screen.

```bash
kill -USR1 <pid>    # emergency vehicle  -> everything RED for -e seconds
kill -USR2 <pid>    # pedestrian request -> all-red WALK phase after the current phase
kill -INT  <pid>    # graceful shutdown (same as Ctrl-C)
```

## Process architecture

```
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

Signals sent by the controller to a light: `SIGUSR1` = GREEN, `SIGUSR2` = YELLOW,
`SIGHUP` = RED, `SIGTERM` = exit.

Timing plan: `NS GREEN → NS YELLOW → ALL RED → EW GREEN → EW YELLOW → ALL RED → repeat`

## Modules (source files)

| # | Module | Files | Responsibility |
|---|--------|-------|----------------|
| 1 | Controller | `controller.c/.h` | process creation, timing plan, emergency/pedestrian logic, shutdown |
| 2 | Light process | `light.c/.h` | signal handlers, state changes, reporting to the pipe |
| 3 | Monitor / logger | `monitor.c/.h` | reads pipe, ANSI display, log file |
| 4 | Event protocol | `events.c/.h`, `common.c/.h` | fixed-size event record, atomic pipe read/write |
| 5 | Demo generator | `demo.c/.h`, `main.c` | scripted traffic, command-line parsing |

## Unix system calls used

| System call | Where | Purpose |
|-------------|-------|---------|
| `fork()` | controller | create monitor, 4 lights, demo generator |
| `pipe()` | controller | event channel lights/controller → monitor |
| `kill()` | controller, demo | send colour commands and emergency/pedestrian requests |
| `sigaction()` | all processes | install signal handlers / ignore SIGINT, SIGPIPE |
| `sigprocmask()` | controller | block signals around `fork()` (no startup race) |
| `sigsuspend()` | light | atomically wait for a signal (no lost wake-ups) |
| `waitpid()` | controller | reap every child, report exit status |
| `read()` / `write()` | events, monitor | pipe transport, log and screen output |
| `open()` / `close()` | monitor | log file (`O_WRONLY\|O_CREAT\|O_APPEND`) |
| `nanosleep()` / `sleep()` | controller, demo | one-second timing ticks |
| `getpid()` / `getppid()` / `isatty()` | several | identification, terminal detection |

Every call is checked; failures print `perror()` text and lead to a clean shutdown.

## Key design decisions (good viva material)

* **No startup race:** control signals are blocked *before* `fork()`; children install
  handlers, then `sigsuspend()` unblocks them atomically. Default action of `SIGUSR1`
  would otherwise kill a light that was signalled too early.
* **Atomic pipe writes:** an event is 96 bytes, well under `PIPE_BUF`, so events from
  different processes never interleave.
* **Safety:** an all-red clearance interval always separates the two axes; an automated
  test replays the log and fails if NS and EW are ever non-red together.
* **Async-signal-safe handlers:** handlers only set `volatile sig_atomic_t` flags.
* **Clean shutdown / no zombies:** `SIGTERM` to lights, `waitpid()` on each child, close
  the pipe so the monitor reads EOF and exits, then reap the monitor.
* **Ctrl-C handling:** lights and monitor ignore `SIGINT`; only the controller decides when to stop.

## Folder layout

```
Makefile   README.md
src/       C source code (comments in every file)
tests/     run_tests.sh   (23 automated checks)
docs/      TEAM_WORK_SPLIT.md, VIVA_QA.md, DEMO_SCRIPT.md, screenshots/
```
