/*
 * monitor.h - MODULE 3: display + logger process.
 *
 * The only reader of the event pipe.  For every event it
 *   - appends a time-stamped line to the log file (open/write/close), and
 *   - redraws the intersection on the terminal (ANSI) or prints a plain line.
 * It exits by itself when the pipe reaches EOF.
 */
#ifndef MONITOR_H
#define MONITOR_H

#include "common.h"

/* Never returns. */
void monitor_run(int pipe_rfd, const config_t *cfg);

#endif /* MONITOR_H */
