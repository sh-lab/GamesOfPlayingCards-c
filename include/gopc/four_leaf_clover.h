#ifndef GOPC_FOUR_LEAF_CLOVER_H
#define GOPC_FOUR_LEAF_CLOVER_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_FOUR_LEAF_CLOVER_STANDARD 0x0D

typedef struct four_leaf_clover_state {
    gopc_state base;
} four_leaf_clover_state;

_Static_assert(sizeof(four_leaf_clover_state) == 55, "four_leaf_clover_state must be 55 bytes");

typedef enum four_leaf_clover_position_kind {
    GOPC_FOUR_LEAF_CLOVER_FIELD, GOPC_FOUR_LEAF_CLOVER_STOCK, GOPC_FOUR_LEAF_CLOVER_REMOVED
} four_leaf_clover_position_kind;

typedef struct four_leaf_clover_position {
    four_leaf_clover_position_kind kind;
    uint8_t slot, index;
} four_leaf_clover_position;

bool four_leaf_clover_deal(const uint8_t *deck, size_t count, uint8_t rule, four_leaf_clover_state *out_state);

/* All functions below require a valid Four Leaf Clover state. */
bool four_leaf_clover_get_position(const four_leaf_clover_state *state, uint8_t card_id,
                                   four_leaf_clover_position *out_position);
bool four_leaf_clover_field_card_at(const four_leaf_clover_state *state, uint8_t slot, uint8_t *out_id);
uint8_t four_leaf_clover_stock_count(const four_leaf_clover_state *state);

/* Each do function requires its matching can predicate to be true. */
bool four_leaf_clover_can_remove(const four_leaf_clover_state *state, const uint8_t *card_ids, size_t count);
four_leaf_clover_state four_leaf_clover_do_remove(const four_leaf_clover_state *state, const uint8_t *card_ids, size_t count);
bool four_leaf_clover_is_won(const four_leaf_clover_state *state);
bool four_leaf_clover_is_lost(const four_leaf_clover_state *state);

#endif
