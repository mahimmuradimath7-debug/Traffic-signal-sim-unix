# Team Work Split (4 members)

Each member owns one module and must be able to explain it line by line in the viva.

| Member | Module / files | Be ready to explain |
|--------|----------------|---------------------|
| 1 | Controller – `controller.c/.h` | `fork()` order, signal blocking before fork, timing plan, emergency/pedestrian logic, `waitpid()` shutdown |
| 2 | Light process – `light.c/.h` | `sigaction()`, handler flags, `sigsuspend()` loop, why `sig_atomic_t`, `_exit()` in children |
| 3 | Monitor / logger – `monitor.c/.h` | pipe `read()` loop, EOF handling, `open(O_APPEND)`, ANSI rendering, `isatty()` |
| 4 | Events, demo, main, tests – `events.c`, `demo.c`, `main.c`, `tests/` | atomic pipe writes / `PIPE_BUF`, `kill()` from demo, `getopt()`, test script and safety invariant |

Report and presentation: split chapters the same way (Member 1: introduction + design,
Member 2: signals, Member 3: IPC + output, Member 4: testing + conclusion).
