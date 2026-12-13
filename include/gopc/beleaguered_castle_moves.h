#ifndef GOPC_BELEAGUERED_CASTLE_MOVES_H
#define GOPC_BELEAGUERED_CASTLE_MOVES_H

#include "gopc/beleaguered_castle.h"
#include "gopc/card.h"

typedef enum beleaguered_castle_move_kind {
    GOPC_BELEAGUERED_CASTLE_MOVE_TO_FOUNDATION,
    GOPC_BELEAGUERED_CASTLE_MOVE_TO_TABLEAU
} beleaguered_castle_move_kind;

typedef struct beleaguered_castle_move {
    beleaguered_castle_move_kind kind;
    uint8_t card_id, dest_column;
} beleaguered_castle_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t beleaguered_castle_get_legal_moves(const beleaguered_castle_state *state,
                                          beleaguered_castle_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
beleaguered_castle_state beleaguered_castle_do_move(const beleaguered_castle_state *state, beleaguered_castle_move move);

#endif
