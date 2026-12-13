#ifndef GOPC_CANFIELD_MOVES_H
#define GOPC_CANFIELD_MOVES_H

#include "gopc/canfield.h"
#include "gopc/card.h"

typedef enum canfield_move_kind {
    GOPC_CANFIELD_MOVE_DRAW,
    GOPC_CANFIELD_MOVE_REDEAL,
    GOPC_CANFIELD_MOVE_TO_FOUNDATION,
    GOPC_CANFIELD_MOVE_TO_TABLEAU
} canfield_move_kind;

typedef struct canfield_move {
    canfield_move_kind kind;
    uint8_t card_id, dest_column;
} canfield_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t canfield_get_legal_moves(const canfield_state *state,
                                canfield_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
canfield_state canfield_do_move(const canfield_state *state, canfield_move move);

#endif
