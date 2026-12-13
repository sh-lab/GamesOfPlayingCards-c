#ifndef GOPC_PYRAMID_MOVES_H
#define GOPC_PYRAMID_MOVES_H

#include "gopc/card.h"
#include "gopc/pyramid.h"

typedef enum pyramid_move_kind {
    GOPC_PYRAMID_MOVE_DRAW, GOPC_PYRAMID_MOVE_REDEAL,
    GOPC_PYRAMID_MOVE_REMOVE_KING, GOPC_PYRAMID_MOVE_REMOVE_PAIR
} pyramid_move_kind;

typedef struct pyramid_move {
    pyramid_move_kind kind;
    uint8_t first_id, second_id;
} pyramid_move;

/* Return the total, writing at most capacity moves if out_moves is non-null. */
size_t pyramid_get_legal_moves(const pyramid_state *state, pyramid_move *out_moves, size_t capacity);
/* Requires a legal move for this state. */
pyramid_state pyramid_do_move(const pyramid_state *state, pyramid_move move);

#endif
