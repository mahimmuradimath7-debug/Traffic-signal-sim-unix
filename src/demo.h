/*
 * demo.h - MODULE 5: automatic event generator (used with --demo).
 *
 * Plays the role of "traffic" in the simulation: a scripted sequence of
 * pedestrian requests (SIGUSR2) and emergency vehicles (SIGUSR1) that it
 * sends to its parent, the controller, using kill().
 */
#ifndef DEMO_H
#define DEMO_H

/* Never returns. */
void demo_run(void);

#endif /* DEMO_H */
