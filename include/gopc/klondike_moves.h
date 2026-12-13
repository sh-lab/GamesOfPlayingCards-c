#ifndef GOPC_KLONDIKE_MOVES_H
#define GOPC_KLONDIKE_MOVES_H

#include "gopc/klondike.h"
#include "gopc/card.h"

typedef enum klondike_move_kind {
    GOPC_KLONDIKE_MOVE_DRAW,
    GOPC_KLONDIKE_MOVE_REDEAL,
    GOPC_KLONDIKE_MOVE_TO_FOUNDATION,
    GOPC_KLONDIKE_MOVE_TO_TABLEAU
} klondike_move_kind;

typedef struct klondike_move {
    klondike_move_kind kind;
    uint8_t card_id, dest_column;
} klondike_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t klondike_get_legal_moves(const klondike_state *state,
                                klondike_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
klondike_state klondike_do_move(const klondike_state *state, klondike_move move);

#endif
