/*
 * controller.h - MODULE 1: traffic controller (the parent process).
 *
 * Creates the pipe, forks the monitor, the four light processes and
 * (optionally) the demo generator, then drives the signal timing plan:
 *
 *     NS GREEN -> NS YELLOW -> ALL RED -> EW GREEN -> EW YELLOW -> ALL RED
 *
 * It reacts to asynchronous signals:
 *     SIGUSR1  emergency vehicle  (everything RED for a while)
 *     SIGUSR2  pedestrian request (all-red WALK phase after this phase)
 *     SIGINT / SIGTERM  graceful shutdown
 */
#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "common.h"

/* Runs the whole simulation; returns the process exit status. */
int controller_run(const config_t *cfg);

#endif /* CONTROLLER_H */
