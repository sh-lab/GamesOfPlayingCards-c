#ifndef GOPC_YUKON_MOVES_H
#define GOPC_YUKON_MOVES_H

#include "gopc/yukon.h"
#include "gopc/card.h"

typedef enum yukon_move_kind {
    GOPC_YUKON_MOVE_OPEN,
    GOPC_YUKON_MOVE_TO_FOUNDATION,
    GOPC_YUKON_MOVE_TO_TABLEAU
} yukon_move_kind;

typedef struct yukon_move {
    yukon_move_kind kind;
    uint8_t card_id, dest_column;
} yukon_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t yukon_get_legal_moves(const yukon_state *state,
                             yukon_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
yukon_state yukon_do_move(const yukon_state *state, yukon_move move);

#endif
