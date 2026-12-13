#ifndef GOPC_CALCULATION_H
#define GOPC_CALCULATION_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_CALCULATION_STANDARD 0x09

typedef struct calculation_state {
    gopc_state base;
} calculation_state;

_Static_assert(sizeof(calculation_state) == 55, "calculation_state must be 55 bytes");

typedef enum calculation_position_kind {
    GOPC_CALCULATION_TABLEAU, GOPC_CALCULATION_STOCK, GOPC_CALCULATION_WASTE,
    GOPC_CALCULATION_FOUNDATION
} calculation_position_kind;

typedef struct calculation_position {
    calculation_position_kind kind;
    uint8_t column, index;
} calculation_position;

bool calculation_deal(const uint8_t *deck, size_t count, uint8_t rule, calculation_state *out_state);

/* All functions below require a valid Calculation state. */
bool calculation_get_position(const calculation_state *state, uint8_t card_id,
                              calculation_position *out_position);
uint8_t calculation_stock_count(const calculation_state *state);
bool calculation_waste_top(const calculation_state *state, uint8_t *out_id);
uint8_t calculation_tableau_count(const calculation_state *state, uint8_t column);
bool calculation_tableau_card_at(const calculation_state *state, uint8_t column, uint8_t index, uint8_t *out_id);
bool calculation_foundation_top(const calculation_state *state, uint8_t column, uint8_t *out_id);
bool calculation_next_rank(const calculation_state *state, uint8_t column, uint8_t *out_rank);

/* Each do function requires its matching can predicate to be true. */
bool calculation_can_draw(const calculation_state *state);
calculation_state calculation_do_draw(const calculation_state *state);
bool calculation_can_move_to_tableau(const calculation_state *state, uint8_t card_id, uint8_t dest_column);
calculation_state calculation_do_move_to_tableau(const calculation_state *state, uint8_t card_id, uint8_t dest_column);
bool calculation_can_move_to_foundation(const calculation_state *state, uint8_t card_id, uint8_t dest_column);
calculation_state calculation_do_move_to_foundation(const calculation_state *state, uint8_t card_id, uint8_t dest_column);
bool calculation_is_won(const calculation_state *state);
bool calculation_is_lost(const calculation_state *state);

#endif
