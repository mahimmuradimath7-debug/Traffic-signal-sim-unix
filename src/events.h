/*
 * events.h - fixed-size event records sent through the pipe.
 *
 * Every light process and the controller are WRITERS; the monitor process
 * is the single READER.  An event is smaller than PIPE_BUF, so each write()
 * is atomic and events from different processes never interleave.
 */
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
