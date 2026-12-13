#ifndef GOPC_FREECELL_MOVES_H
#define GOPC_FREECELL_MOVES_H

#include "gopc/freecell.h"
#include "gopc/card.h"

typedef enum freecell_move_kind {
    GOPC_FREECELL_MOVE_TO_CELL,
    GOPC_FREECELL_MOVE_TO_FOUNDATION,
    GOPC_FREECELL_MOVE_TO_TABLEAU
} freecell_move_kind;

typedef struct freecell_move {
    freecell_move_kind kind;
    uint8_t card_id, dest_column;
} freecell_move;

/* Returns the total and writes at most capacity moves, in order, if out_moves is non-null. */
size_t freecell_get_legal_moves(const freecell_state *state,
                                freecell_move *out_moves, size_t capacity);
/* Requires a legal move in this state. */
freecell_state freecell_do_move(const freecell_state *state, freecell_move move);

#endif
