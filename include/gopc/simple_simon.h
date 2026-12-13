#ifndef GOPC_SIMPLE_SIMON_H
#define GOPC_SIMPLE_SIMON_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_SIMPLE_SIMON_STANDARD 0x0E

bool simple_simon_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state);

/* All functions below require a valid Simple Simon state. */
uint8_t simple_simon_tableau_count(const gopc_state *state, uint8_t column);
bool simple_simon_tableau_card_at(const gopc_state *state, uint8_t column, uint8_t index,
                                  uint8_t *out_id);
bool simple_simon_is_suit_complete(const gopc_state *state, uint8_t suit);

/* Each do function requires its matching can predicate to be true. */
bool simple_simon_can_move_to_foundation(const gopc_state *state, uint8_t card_id);
gopc_state simple_simon_do_move_to_foundation(const gopc_state *state, uint8_t card_id);
bool simple_simon_can_move_to_tableau(const gopc_state *state, uint8_t card_id, uint8_t dest_column);
gopc_state simple_simon_do_move_to_tableau(const gopc_state *state, uint8_t card_id,
                                           uint8_t dest_column);
bool simple_simon_is_won(const gopc_state *state);
bool simple_simon_is_lost(const gopc_state *state);

#endif
