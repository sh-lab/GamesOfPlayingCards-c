#ifndef GOPC_FOUR_LEAF_CLOVER_MOVES_H
#define GOPC_FOUR_LEAF_CLOVER_MOVES_H

#include "gopc/card.h"
#include "gopc/four_leaf_clover.h"

typedef enum four_leaf_clover_move_kind {
    GOPC_FOUR_LEAF_CLOVER_MOVE_REMOVE
} four_leaf_clover_move_kind;

typedef struct four_leaf_clover_move {
    four_leaf_clover_move_kind kind;
    uint8_t card_ids[5];
    uint8_t count;
} four_leaf_clover_move;

/* Return the total, writing at most capacity moves if out_moves is non-null. */
size_t four_leaf_clover_get_legal_moves(const four_leaf_clover_state *state,
                                        four_leaf_clover_move *out_moves, size_t capacity);
/* Requires a legal move for this state. */
four_leaf_clover_state four_leaf_clover_do_move(const four_leaf_clover_state *state, four_leaf_clover_move move);

#endif
