/*
 * light.h - MODULE 2: traffic light process.
 *
 * One light process exists per direction (N, S, E, W).  It sleeps in
 * sigsuspend() and changes colour only when the controller sends a signal:
 *
 *     SIGUSR1 -> GREEN     SIGUSR2 -> YELLOW     SIGHUP -> RED
 *     SIGTERM -> terminate cleanly
 */
#ifndef LIGHT_H
#define LIGHT_H

#include <signal.h>

/*
 * Never returns.  'wait_mask' is the signal mask used while waiting
 * (everything unblocked); the caller must have blocked the control signals
 * before fork() so that no signal can arrive before the handlers exist.
 */
void light_run(int id, int pipe_wfd, const sigset_t *wait_mask);

#endif /* LIGHT_H */
