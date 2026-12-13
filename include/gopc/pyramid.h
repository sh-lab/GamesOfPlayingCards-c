#ifndef GOPC_PYRAMID_H
#define GOPC_PYRAMID_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_PYRAMID_STANDARD 0x08

typedef enum pyramid_position_kind {
    GOPC_PYRAMID_FIELD, GOPC_PYRAMID_STOCK, GOPC_PYRAMID_DISCARD,
    GOPC_PYRAMID_HAND, GOPC_PYRAMID_JOKER, GOPC_PYRAMID_REMOVED
} pyramid_position_kind;

typedef struct pyramid_position {
    pyramid_position_kind kind;
    uint8_t row, column, index, slot;
} pyramid_position;

bool pyramid_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state);

/* All functions below require a valid Pyramid state. */
bool pyramid_get_position(const gopc_state *state, uint8_t card_id, pyramid_position *out_position);
bool pyramid_field_card_at(const gopc_state *state, uint8_t row, uint8_t column, uint8_t *out_id);
bool pyramid_joker_at(const gopc_state *state, uint8_t slot, uint8_t *out_id);
bool pyramid_hand_card(const gopc_state *state, uint8_t *out_id);
bool pyramid_discard_top(const gopc_state *state, uint8_t *out_id);
uint8_t pyramid_stock_count(const gopc_state *state);

bool pyramid_can_select_for_remove(const gopc_state *state, uint8_t card_id);

/* Each do function requires its matching can predicate to be true. */
bool pyramid_can_remove_king(const gopc_state *state, uint8_t card_id);
gopc_state pyramid_do_remove_king(const gopc_state *state, uint8_t card_id);
bool pyramid_can_remove_pair(const gopc_state *state, uint8_t first_id, uint8_t second_id);
gopc_state pyramid_do_remove_pair(const gopc_state *state, uint8_t first_id, uint8_t second_id);
bool pyramid_can_draw(const gopc_state *state);
gopc_state pyramid_do_draw(const gopc_state *state);
bool pyramid_can_redeal(const gopc_state *state);
gopc_state pyramid_do_redeal(const gopc_state *state);
bool pyramid_is_won(const gopc_state *state);
bool pyramid_is_lost(const gopc_state *state);

#endif
