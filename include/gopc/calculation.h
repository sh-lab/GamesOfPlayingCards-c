#ifndef GOPC_CALCULATION_H
#define GOPC_CALCULATION_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_CALCULATION_STANDARD 0x09

bool calculation_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state);

/* All functions below require a valid Calculation state. */
uint8_t calculation_stock_count(const gopc_state *state);
bool calculation_waste_top(const gopc_state *state, uint8_t *out_id);
uint8_t calculation_tableau_count(const gopc_state *state, uint8_t column);
bool calculation_tableau_card_at(const gopc_state *state, uint8_t column, uint8_t index, uint8_t *out_id);
bool calculation_foundation_top(const gopc_state *state, uint8_t column, uint8_t *out_id);
bool calculation_next_rank(const gopc_state *state, uint8_t column, uint8_t *out_rank);

/* Each do function requires its matching can predicate to be true. */
bool calculation_can_draw(const gopc_state *state);
gopc_state calculation_do_draw(const gopc_state *state);
bool calculation_can_move_to_tableau(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
gopc_state calculation_do_move_to_tableau(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
bool calculation_can_move_to_foundation(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
gopc_state calculation_do_move_to_foundation(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
bool calculation_is_won(const gopc_state *state);
bool calculation_is_lost(const gopc_state *state);

#endif
