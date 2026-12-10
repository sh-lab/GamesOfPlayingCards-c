#ifndef GOPC_STATE_H
#define GOPC_STATE_H

#include <stddef.h>
#include <stdint.h>

typedef struct gopc_state {
    uint8_t position[54];
    uint8_t rule;
} gopc_state;

_Static_assert(sizeof(gopc_state) == 55, "gopc_state must be 55 bytes");
_Static_assert(offsetof(gopc_state, rule) == 54, "unexpected rule offset");

#endif
