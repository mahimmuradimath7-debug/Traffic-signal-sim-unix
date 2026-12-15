# 10-Minute Team Presentation & Live Demo Script (4 Members)

A timed script for presenting **Traffic Signal Simulation Using Unix Processes (Topic #20)** with exact commands and speaking notes for each member, aligned with [TEAM_WORK_SPLIT.md](TEAM_WORK_SPLIT.md) and [VIVA_QA.md](VIVA_QA.md).

---

## Pre-Demo Setup (Before the Timer Starts)

1. Open **two terminal windows** side by side:
   * **Terminal 1:** runs the build, simulation, and tests.
   * **Terminal 2:** inspects processes, sends signals, and displays the log file.
2. In both terminals, move into the repository root:
   ```bash
   cd traffic-signal-sim
   ```
3. Clean any previous build artifacts in Terminal 1 so compilation is demonstrated fresh:
   ```bash
   make clean
   ```

---

## 10-Minute Time Split

| Time | Member | Module Owned | Live Action |
|---|---|---|---|
| **0:00 – 2:30** | Member 1 | Controller ([`src/controller.c`](../src/controller.c)) | Intro, `make` build, launch simulation |
| **2:30 – 5:00** | Member 2 | Light Process ([`src/light.c`](../src/light.c)) | Inspect `ps` process tree, send `SIGUSR2` & `SIGUSR1` |
| **5:00 – 7:30** | Member 3 | Monitor / Logger ([`src/monitor.c`](../src/monitor.c)) | Explain display & pipe EOF, `Ctrl-C` shutdown, `cat` log |
| **7:30 – 10:00** | Member 4 | Events, Demo, Main, Tests ([`src/events.c`](../src/events.c), [`src/demo.c`](../src/demo.c), [`src/main.c`](../src/main.c), [`tests/run_tests.sh`](../tests/run_tests.sh)) | Run `make test` (23 checks), run `-d` demo briefly, wrap up |

---

## Member 1 — Introduction, Architecture & Controller (`0:00 – 2:30`)

### 0:00 – 0:45 | Project Introduction

**What to say:**
> "Good morning everyone. Today our team is presenting **Traffic Signal Simulation Using Unix Processes**, Topic #20.
>
> Instead of simulating a four-way intersection with variables inside a single loop, we model real hardware isolation using **Unix multi-process architecture**. There is one **controller** parent process, one **monitor** process for display and logging, and **four independent light processes** — North, South, East, and West. Every state change happens strictly through **Unix signals**, and every status update flows back through an **unnamed pipe**."

### 0:45 – 1:15 | Build the Project

**Command (Terminal 1):**
```bash
make
```

**What to say:**
> "As you can see, `make` compiles all C modules with `gcc -Wall -Wextra -std=gnu11` with **zero compiler warnings**, producing the `traffic_signal` binary."

### 1:15 – 2:30 | Launch Simulation & Explain Controller (`src/controller.c`)

**Command (Terminal 1):**
```bash
./traffic_signal -g 4 -y 2 -r 1
```

**What to say (pointing at the live display):**
> "We are running with 4-second green, 2-second yellow, and 1-second all-red clearance intervals.
>
> I handled the **Controller module** in `controller.c`. When the controller starts, `spawn_all()` first creates an unnamed `pipe()`, then calls `sigprocmask(SIG_BLOCK, ...)` *before* calling `fork()`. Blocking signals before `fork()` prevents a startup race condition where a child light could be killed by `SIGUSR1` before installing its signal handler.
>
> Next, it forks the monitor process and the four light processes, calling `fflush(NULL)` before each `fork()` so stdio buffers are never duplicated.
>
> In `main_loop()`, the controller executes a strict safety plan using one-second `nanosleep()` ticks: `NS GREEN -> NS YELLOW -> ALL RED clearance -> EW GREEN -> EW YELLOW -> ALL RED clearance`. Notice it installs signal handlers without `SA_RESTART`, so an emergency signal immediately interrupts `nanosleep()`.
>
> I'll now hand over to Member 2 to show the live processes and explain how each light responds to signals."

---

## Member 2 — Light Processes & Live Signal Control (`2:30 – 5:00`)

### 2:30 – 3:15 | Inspect the Live Process Tree

**Command (Terminal 2):**
* **Ubuntu / Linux:**
  ```bash
  ps --forest -o pid,ppid,stat,cmd -C traffic_signal
  ```
* **macOS (BSD `ps`):**
  ```bash
  ps -eo pid,ppid,stat,comm | grep traffic_signal
  ```

**What to say:**
> "Thanks. In Terminal 2, `ps` confirms what the screen header shows: there are **6 real OS processes** running concurrently — one parent controller and five child processes (the monitor plus North, South, East, and West lights), each with its own PID and address space."

### 3:15 – 3:55 | Explain the Light Process (`src/light.c`)

**What to say:**
> "I owned the **Light module** in `light.c`. Each light process starts in `RED` and uses `sigaction()` to register handlers for four control signals from the controller: `SIGUSR1` for GREEN, `SIGUSR2` for YELLOW, `SIGHUP` for RED, and `SIGTERM` to exit.
>
> We ignore `SIGINT` inside the lights because pressing `Ctrl-C` sends `SIGINT` to the whole foreground process group — only the controller decides when to shut down.
>
> Inside the signal handler `on_signal()`, we never call `printf()` or `malloc()`; it only sets a `volatile sig_atomic_t` flag `g_request` so it remains async-signal-safe. Then the main loop uses `sigsuspend()`, which atomically unblocks the control signals and puts the process to sleep with zero CPU spin and no lost wake-ups. When exiting, a light calls `_exit(0)` rather than `exit()` so it doesn't flush parent buffers."

### 3:55 – 5:00 | Trigger Live Pedestrian & Emergency Signals

*(Read the **controller PID** displayed at the bottom of Terminal 1, e.g., `PIDs : controller 12345 | ...`.)*

**Command 1 — Pedestrian crossing request (Terminal 2):**
```bash
kill -USR2 <controller_pid>
```

**What to say (pointing at Terminal 1):**
> "Now I'm sending `SIGUSR2` to the controller to simulate a **pedestrian button press**. Notice it does not cut off a green light mid-phase — it finishes the active phase, transitions through yellow and all-red, and then enters the `PEDESTRIAN WALK` all-red phase for 5 seconds."

*(Wait ~4–5 seconds until `PEDESTRIAN WALK` is shown, then run Command 2.)*

**Command 2 — Emergency vehicle override (Terminal 2):**
```bash
kill -USR1 <controller_pid>
```

**What to say (pointing at Terminal 1):**
> "Next, I'm sending `SIGUSR1` for an **emergency vehicle**. Unlike pedestrian requests, an emergency immediately aborts the current green or yellow tick, forces **all four lights to RED** for 5 seconds, and afterward safely restarts the interrupted axis from `GREEN`.
>
> Over to Member 3 to explain the monitor, logging, and clean shutdown."

---

## Member 3 — Monitor, Pipe IPC, Shutdown & Logs (`5:00 – 7:30`)

### 5:00 – 5:50 | Explain the Monitor & Logger (`src/monitor.c`)

**What to say:**
> "Thank you. I implemented the **Monitor and Logger** in `monitor.c`.
>
> The monitor is the single reader on the unnamed pipe. Both the controller and all four lights write events to this pipe, and the monitor reads them in a loop with `event_recv()`.
>
> On startup, it opens the log file using the POSIX `open()` syscall with `O_WRONLY | O_CREAT | O_APPEND`. It also calls `isatty(STDOUT_FILENO)`: when attached to an interactive terminal without `-n`, it draws the live ANSI colour screen you see on the left; when redirected to a file or run with `-n`, it prints plain timestamped lines.
>
> Notice `EV_TICK` updates the on-screen countdown every second without cluttering the log file, whereas actual light transitions, phase changes, and messages are formatted with `localtime_r()` and written to disk."

### 5:50 – 6:40 | Graceful Shutdown & Zombie Check

**Action (Terminal 1):** Press **`Ctrl-C`** *(or run `kill -INT <controller_pid>` in Terminal 2)*.

**What to say (pointing at the simulation summary printed in Terminal 1):**
> "Pressing `Ctrl-C` triggers graceful shutdown. Notice the simulation summary printed at the end: cycles completed, emergency overrides, pedestrian crossings, light state changes, and run time.
>
> Behind the scenes, the controller sends `SIGTERM` to every light process and calls `waitpid()` on each child in a loop retrying on `EINTR`, logging `exited, status 0` for all four lights. Only *after* reaping the lights does the controller close the last write end of the pipe. That makes `read()` in the monitor return `0` (EOF), so the monitor flushes the log, closes the descriptor, and exits cleanly — leaving zero zombie processes."

**Command (Terminal 2 — confirm no leftover processes):**
```bash
pgrep -lf traffic_signal || echo "No leftover processes"
```

**What to say:**
> "As verified, no `traffic_signal` processes remain running."

### 6:40 – 7:30 | Inspect the Timestamped Log

**Command (Terminal 2):**
```bash
cat traffic_signal.log
```

**What to say:**
> "And here in `traffic_signal.log`, we have the full timestamped audit trail: session header, all four lights reporting `ready` with their PIDs, every `NS` and `EW` phase, the `Pedestrian crossing`, the `EMERGENCY vehicle` override, all four children exiting with status 0, and the session end marker.
>
> Now Member 4 will cover the event protocol, demo mode, and automated verification."

---

## Member 4 — Event Protocol, Demo Mode, Automated Tests & Conclusion (`7:30 – 10:00`)

### 7:30 – 8:30 | Run Automated Tests & Explain Events / CLI / Tests

**Command (Terminal 1):**
```bash
make test
```
*(Takes ~42 seconds; speak through the explanation below while the 7 test groups run live.)*

**What to say (while `make test` executes):**
> "Thanks. I owned `events.c`, `demo.c`, `main.c`, and our test suite `tests/run_tests.sh`, which is running now.
>
> First, in `events.c` and `events.h`: since five processes (four lights plus the controller) write to the same pipe concurrently, we send fixed-size `event_t` structs. Because `sizeof(event_t)` is well below `PIPE_BUF` (at least 512 bytes in POSIX, 4096 bytes on Linux), each `write()` is guaranteed atomic by the kernel — records from different processes never interleave.
>
> Second, in `main.c`, CLI options are parsed via `getopt()` and validated with `strtol()` so invalid timings or stray arguments are rejected cleanly.
>
> Third, while it runs, here is what `tests/run_tests.sh` verifies across 23 automated checks:
> - Normal 2-cycle execution, verifying 4 distinct light PIDs and zero leftover processes.
> - A **safety invariant check** using `awk` that replays the entire log and fails if North/South and East/West are ever non-RED at the same time.
> - `SIGUSR1` emergency override, `SIGUSR2` pedestrian request, `SIGINT` and `SIGTERM` clean shutdowns, and invalid argument rejection."

### 8:30 – 9:30 | Verify Test Output & Show Scripted Demo Mode (`src/demo.c`)

*(Wait for `Result: 23 passed, 0 failed` to appear.)*

**What to say:**
> "All **23 checks passed with 0 failures**. Finally, for unattended demonstrations, `-d` spawns an extra child process (`demo.c`) that automatically sends `SIGUSR2` and `SIGUSR1` on a scripted schedule."

**Command (Terminal 1 — run for ~9–10 seconds until the first scripted pedestrian event triggers at 7s, then press `Ctrl-C`):**
```bash
./traffic_signal -d -g 3 -y 1 -r 1
```

### 9:30 – 10:00 | Conclusion

**What to say:**
> "To summarize, this project demonstrates core Unix systems programming concepts working together reliably: `fork()`, `pipe()`, `sigaction()`, `sigprocmask()`, `sigsuspend()`, `kill()`, `waitpid()`, and atomic pipe I/O — verified with a 23-check test suite and zero safety conflicts.
>
> Thank you! We are ready for your questions."

---

## Quick Backup Tips

* **Plain-text fallback (if ANSI colors look off over SSH or projector):**
  ```bash
  ./traffic_signal -g 4 -y 2 -r 1 -n
  ```
* **Reset the log file between practice runs:**
  ```bash
  rm -f traffic_signal.log
  ```
* **Review likely examiner questions:** See [VIVA_QA.md](VIVA_QA.md).
