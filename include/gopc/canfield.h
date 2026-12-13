#ifndef GOPC_CANFIELD_H
#define GOPC_CANFIELD_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_CANFIELD_STANDARD 0x0B

bool canfield_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state);

/* All functions below require a valid Canfield state. */
uint8_t canfield_stock_count(const gopc_state *state);
uint8_t canfield_waste_count(const gopc_state *state);
uint8_t canfield_reserve_count(const gopc_state *state);
bool canfield_waste_top(const gopc_state *state, uint8_t *out_id);
bool canfield_reserve_top(const gopc_state *state, uint8_t *out_id);
uint8_t canfield_tableau_count(const gopc_state *state, uint8_t column);
bool canfield_tableau_card_at(const gopc_state *state, uint8_t column, uint8_t index, uint8_t *out_id);
uint8_t canfield_foundation_base_rank(const gopc_state *state);
bool canfield_foundation_top(const gopc_state *state, uint8_t suit, uint8_t *out_id);

/* Each do function requires its matching can predicate to be true. */
bool canfield_can_draw(const gopc_state *state);
gopc_state canfield_do_draw(const gopc_state *state);
bool canfield_can_redeal(const gopc_state *state);
gopc_state canfield_do_redeal(const gopc_state *state);
bool canfield_can_move_to_foundation(const gopc_state *state, uint8_t card_id);
gopc_state canfield_do_move_to_foundation(const gopc_state *state, uint8_t card_id);
bool canfield_can_move_to_tableau(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
gopc_state canfield_do_move_to_tableau(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
bool canfield_is_won(const gopc_state *state);
bool canfield_is_lost(const gopc_state *state);

#endif
