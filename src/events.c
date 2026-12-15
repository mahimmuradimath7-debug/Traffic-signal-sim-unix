#include "events.h"

void event_fill(event_t *ev, int type, int id, int state, int value,
                const char *text)
{
    memset(ev, 0, sizeof *ev);
    ev->type  = type;
    ev->id    = id;
    ev->state = state;
    ev->value = value;
    ev->pid   = getpid();
    ev->ts    = time(NULL);
    if (text != NULL)
        snprintf(ev->text, sizeof ev->text, "%s", text);
}

int event_send(int fd, const event_t *ev)
{
    ssize_t n;

    do {
        n = write(fd, ev, sizeof *ev);
    } while (n == -1 && errno == EINTR);

    if (n == -1)
        return -1;
    if ((size_t)n != sizeof *ev) {
        errno = EIO;
        return -1;
    }
    return 0;
}

int event_recv(int fd, event_t *ev)
{
    char  *p    = (char *)ev;
    size_t have = 0;

    while (have < sizeof *ev) {
        ssize_t n = read(fd, p + have, sizeof *ev - have);
        if (n == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)                 /* EOF */
            return (have == 0) ? 0 : -1;
        have += (size_t)n;
    }
    return 1;
}
