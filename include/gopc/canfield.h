#ifndef GOPC_CANFIELD_H
#define GOPC_CANFIELD_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_CANFIELD_STANDARD 0x0B

typedef struct canfield_state {
    gopc_state base;
} canfield_state;

_Static_assert(sizeof(canfield_state) == 55, "canfield_state must be 55 bytes");

typedef enum canfield_position_kind {
    GOPC_CANFIELD_TABLEAU, GOPC_CANFIELD_RESERVE, GOPC_CANFIELD_STOCK,
    GOPC_CANFIELD_WASTE, GOPC_CANFIELD_FOUNDATION
} canfield_position_kind;

typedef struct canfield_position {
    canfield_position_kind kind;
    uint8_t column, index, suit;
} canfield_position;

bool canfield_deal(const uint8_t *deck, size_t count, uint8_t rule, canfield_state *out_state);

/* All functions below require a valid Canfield state. */
bool canfield_get_position(const canfield_state *state, uint8_t card_id,
                           canfield_position *out_position);
uint8_t canfield_stock_count(const canfield_state *state);
uint8_t canfield_waste_count(const canfield_state *state);
uint8_t canfield_reserve_count(const canfield_state *state);
bool canfield_waste_top(const canfield_state *state, uint8_t *out_id);
bool canfield_reserve_top(const canfield_state *state, uint8_t *out_id);
uint8_t canfield_tableau_count(const canfield_state *state, uint8_t column);
bool canfield_tableau_card_at(const canfield_state *state, uint8_t column, uint8_t index, uint8_t *out_id);
uint8_t canfield_foundation_base_rank(const canfield_state *state);
bool canfield_foundation_top(const canfield_state *state, uint8_t suit, uint8_t *out_id);

/* Each do function requires its matching can predicate to be true. */
bool canfield_can_draw(const canfield_state *state);
canfield_state canfield_do_draw(const canfield_state *state);
bool canfield_can_redeal(const canfield_state *state);
canfield_state canfield_do_redeal(const canfield_state *state);
bool canfield_can_move_to_foundation(const canfield_state *state, uint8_t card_id);
canfield_state canfield_do_move_to_foundation(const canfield_state *state, uint8_t card_id);
bool canfield_can_move_to_tableau(const canfield_state *state, uint8_t card_id, uint8_t dest_column);
canfield_state canfield_do_move_to_tableau(const canfield_state *state, uint8_t card_id, uint8_t dest_column);
bool canfield_is_won(const canfield_state *state);
bool canfield_is_lost(const canfield_state *state);

#endif
