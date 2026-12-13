#ifndef GOPC_SIMPLE_SIMON_H
#define GOPC_SIMPLE_SIMON_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_SIMPLE_SIMON_STANDARD 0x0E

typedef struct simple_simon_state {
    gopc_state base;
} simple_simon_state;

_Static_assert(sizeof(simple_simon_state) == 55, "simple_simon_state must be 55 bytes");

typedef enum simple_simon_position_kind {
    GOPC_SIMPLE_SIMON_TABLEAU, GOPC_SIMPLE_SIMON_FOUNDATION
} simple_simon_position_kind;

typedef struct simple_simon_position {
    simple_simon_position_kind kind;
    uint8_t column, index, suit;
} simple_simon_position;

bool simple_simon_deal(const uint8_t *deck, size_t count, uint8_t rule, simple_simon_state *out_state);

/* All functions below require a valid Simple Simon state. */
bool simple_simon_get_position(const simple_simon_state *state, uint8_t card_id,
                               simple_simon_position *out_position);
uint8_t simple_simon_tableau_count(const simple_simon_state *state, uint8_t column);
bool simple_simon_tableau_card_at(const simple_simon_state *state, uint8_t column, uint8_t index,
                                  uint8_t *out_id);
bool simple_simon_is_suit_complete(const simple_simon_state *state, uint8_t suit);

/* Each do function requires its matching can predicate to be true. */
bool simple_simon_can_move_to_foundation(const simple_simon_state *state, uint8_t card_id);
simple_simon_state simple_simon_do_move_to_foundation(const simple_simon_state *state, uint8_t card_id);
bool simple_simon_can_move_to_tableau(const simple_simon_state *state, uint8_t card_id, uint8_t dest_column);
simple_simon_state simple_simon_do_move_to_tableau(const simple_simon_state *state, uint8_t card_id,
                                           uint8_t dest_column);
bool simple_simon_is_won(const simple_simon_state *state);
bool simple_simon_is_lost(const simple_simon_state *state);

#endif
