#include "common.h"

const char *light_name(int id)
{
    static const char *names[NUM_LIGHTS] = { "NORTH", "SOUTH", "EAST", "WEST" };
    return (id >= 0 && id < NUM_LIGHTS) ? names[id] : "?";
}

const char *state_name(int state)
{
    switch (state) {
    case STATE_RED:    return "RED";
    case STATE_YELLOW: return "YELLOW";
    case STATE_GREEN:  return "GREEN";
    default:           return "?";
    }
}

void die(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}
