#ifndef GOPC_CALCULATION_MOVES_H
#define GOPC_CALCULATION_MOVES_H

#include "gopc/calculation.h"
#include "gopc/card.h"

typedef enum calculation_move_kind {
    GOPC_CALCULATION_MOVE_DRAW,
    GOPC_CALCULATION_MOVE_TO_TABLEAU,
    GOPC_CALCULATION_MOVE_TO_FOUNDATION
} calculation_move_kind;

typedef struct calculation_move {
    calculation_move_kind kind;
    uint8_t card_id, dest_column;
} calculation_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t calculation_get_legal_moves(const calculation_state *state,
                                   calculation_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
calculation_state calculation_do_move(const calculation_state *state, calculation_move move);

#endif
