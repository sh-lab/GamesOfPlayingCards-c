#ifndef GOPC_GOLF_MOVES_H
#define GOPC_GOLF_MOVES_H

#include "gopc/golf.h"
#include "gopc/card.h"

typedef enum golf_move_kind {
    GOPC_GOLF_MOVE_DRAW,
    GOPC_GOLF_MOVE_TO_HAND
} golf_move_kind;

typedef struct golf_move {
    golf_move_kind kind;
    uint8_t card_id;
} golf_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t golf_get_legal_moves(const golf_state *state,
                            golf_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
golf_state golf_do_move(const golf_state *state, golf_move move);

#endif
