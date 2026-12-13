#ifndef GOPC_SIMPLE_SIMON_MOVES_H
#define GOPC_SIMPLE_SIMON_MOVES_H

#include "gopc/simple_simon.h"
#include "gopc/card.h"

typedef enum simple_simon_move_kind {
    GOPC_SIMPLE_SIMON_MOVE_TO_FOUNDATION,
    GOPC_SIMPLE_SIMON_MOVE_TO_TABLEAU
} simple_simon_move_kind;

typedef struct simple_simon_move {
    simple_simon_move_kind kind;
    uint8_t card_id, dest_column;
} simple_simon_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t simple_simon_get_legal_moves(const simple_simon_state *state,
                                    simple_simon_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
simple_simon_state simple_simon_do_move(const simple_simon_state *state, simple_simon_move move);

#endif
