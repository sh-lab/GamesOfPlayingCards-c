#ifndef GOPC_STATE_H
#define GOPC_STATE_H

#include <stddef.h>
#include <stdint.h>

/* Position of a card excluded from the deck for this game. */
#define GOPC_POSITION_OUTSIDE 0xFF

typedef struct gopc_state {
    uint8_t position[54];
    uint8_t rule;
} gopc_state;

_Static_assert(sizeof(gopc_state) == 55, "gopc_state must be 55 bytes");
_Static_assert(offsetof(gopc_state, rule) == 54, "unexpected rule offset");

#endif
