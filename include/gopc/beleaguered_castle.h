#ifndef GOPC_BELEAGUERED_CASTLE_H
#define GOPC_BELEAGUERED_CASTLE_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_BELEAGUERED_CASTLE_STANDARD 0x0C

typedef enum beleaguered_castle_position_kind {
    GOPC_BELEAGUERED_CASTLE_TABLEAU, GOPC_BELEAGUERED_CASTLE_FOUNDATION
} beleaguered_castle_position_kind;

typedef struct beleaguered_castle_position {
    beleaguered_castle_position_kind kind;
    uint8_t column, index, suit;
} beleaguered_castle_position;

bool beleaguered_castle_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state);

/* All functions below require a valid Beleaguered Castle state. */
bool beleaguered_castle_get_position(const gopc_state *state, uint8_t card_id,
                                     beleaguered_castle_position *out_position);
uint8_t beleaguered_castle_tableau_count(const gopc_state *state, uint8_t column);
bool beleaguered_castle_tableau_card_at(const gopc_state *state, uint8_t column, uint8_t index,
                                        uint8_t *out_id);
bool beleaguered_castle_foundation_top(const gopc_state *state, uint8_t suit, uint8_t *out_id);

/* Each do function requires its matching can predicate to be true. */
bool beleaguered_castle_can_move_to_foundation(const gopc_state *state, uint8_t card_id);
gopc_state beleaguered_castle_do_move_to_foundation(const gopc_state *state, uint8_t card_id);
bool beleaguered_castle_can_move_to_tableau(const gopc_state *state, uint8_t card_id,
                                           uint8_t dest_column);
gopc_state beleaguered_castle_do_move_to_tableau(const gopc_state *state, uint8_t card_id,
                                                 uint8_t dest_column);
bool beleaguered_castle_is_won(const gopc_state *state);
bool beleaguered_castle_is_lost(const gopc_state *state);

#endif
