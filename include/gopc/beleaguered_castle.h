#ifndef GOPC_BELEAGUERED_CASTLE_H
#define GOPC_BELEAGUERED_CASTLE_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_BELEAGUERED_CASTLE_STANDARD 0x0C

typedef struct beleaguered_castle_state {
    gopc_state base;
} beleaguered_castle_state;

_Static_assert(sizeof(beleaguered_castle_state) == 55, "beleaguered_castle_state must be 55 bytes");

typedef enum beleaguered_castle_position_kind {
    GOPC_BELEAGUERED_CASTLE_TABLEAU, GOPC_BELEAGUERED_CASTLE_FOUNDATION
} beleaguered_castle_position_kind;

typedef struct beleaguered_castle_position {
    beleaguered_castle_position_kind kind;
    uint8_t column, index, suit;
} beleaguered_castle_position;

bool beleaguered_castle_deal(const uint8_t *deck, size_t count, uint8_t rule, beleaguered_castle_state *out_state);

/* All functions below require a valid Beleaguered Castle state. */
bool beleaguered_castle_get_position(const beleaguered_castle_state *state, uint8_t card_id,
                                     beleaguered_castle_position *out_position);
uint8_t beleaguered_castle_tableau_count(const beleaguered_castle_state *state, uint8_t column);
bool beleaguered_castle_tableau_card_at(const beleaguered_castle_state *state, uint8_t column, uint8_t index,
                                        uint8_t *out_id);
bool beleaguered_castle_foundation_top(const beleaguered_castle_state *state, uint8_t suit, uint8_t *out_id);

/* Each do function requires its matching can predicate to be true. */
bool beleaguered_castle_can_move_to_foundation(const beleaguered_castle_state *state, uint8_t card_id);
beleaguered_castle_state beleaguered_castle_do_move_to_foundation(const beleaguered_castle_state *state, uint8_t card_id);
bool beleaguered_castle_can_move_to_tableau(const beleaguered_castle_state *state, uint8_t card_id,
                                           uint8_t dest_column);
beleaguered_castle_state beleaguered_castle_do_move_to_tableau(const beleaguered_castle_state *state, uint8_t card_id,
                                                 uint8_t dest_column);
bool beleaguered_castle_is_won(const beleaguered_castle_state *state);
bool beleaguered_castle_is_lost(const beleaguered_castle_state *state);

#endif
