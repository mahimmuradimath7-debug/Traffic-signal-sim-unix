/*
 * common.h - shared definitions for the Traffic Signal Simulation project.
 *
 * Project : Unix System Programming Macro Project, Topic #20
 *           "Traffic Signal Simulation Using Unix Processes"
 * Platform: Ubuntu Linux, C (gcc -Wall -Wextra)
 */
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
