# Likely Viva Questions and Answers

**Q1. Why is each light a separate process?**
It models independent devices: each has its own PID, address space and signal handlers, and is controlled only through signals, which demonstrates process creation and signal-based IPC.

**Q2. Which signal does what?**
Controller to light: SIGUSR1 = green, SIGUSR2 = yellow, SIGHUP = red, SIGTERM = exit. External to controller: SIGUSR1 = emergency, SIGUSR2 = pedestrian, SIGINT/SIGTERM = shutdown.

**Q3. Why `sigaction()` instead of `signal()`?**
Portable, well-defined semantics (handler stays installed, controllable `sa_flags` and masks). We deliberately do not use `SA_RESTART` so that `nanosleep()` is interrupted and the controller reacts quickly.

**Q4. What is the race you avoided with `sigprocmask()` and `sigsuspend()`?**
If the controller signalled a light before it installed its handler, the default action of SIGUSR1 would kill it. Signals are blocked before `fork()`. In the light, `sigsuspend()` unblocks them and sleeps atomically, so a signal cannot slip in between "check flag" and "go to sleep".

**Q5. Why do handlers only set a flag?**
Only async-signal-safe functions may be called in handlers (no `printf`, `malloc`). The main loop does the real work after seeing the `volatile sig_atomic_t` flag.

**Q6. How do the processes talk to the monitor?**
Through one unnamed pipe created with `pipe()` before the forks. Lights and controller write fixed-size event records; the monitor is the only reader. Records are below `PIPE_BUF`, so each `write()` is atomic.

**Q7. How does the monitor know when to stop?**
`read()` returns 0 (EOF) when every write end is closed. The controller closes its end last, after reaping the lights, which is why each child closes the pipe ends it does not need.

**Q8. How do you avoid zombies?**
The controller calls `waitpid()` on every child (retrying on `EINTR`) and prints how each ended. The tests check that no process is left behind.

**Q9. How is an emergency vehicle handled?**
SIGUSR1 sets a flag. The next one-second tick sees it, turns every light red, holds for `-e` seconds, then restarts the interrupted phase from GREEN after the clearance period.

**Q10. How do you guarantee both directions are never green together?**
Only the controller changes colours, one axis at a time, with an all-red interval between axes. `tests/run_tests.sh` replays the log and fails on any conflict.

**Q11. What happens if a light process dies?**
`kill()` fails with `ESRCH`; the controller reports it, stops the simulation and cleans up the others.

**Q12. Why `_exit()` in children and `exit()` in the parent?**
`_exit()` skips `atexit` handlers and stdio flushing, so a child cannot duplicate buffered output of the parent (we also `fflush(NULL)` before every `fork()`).
