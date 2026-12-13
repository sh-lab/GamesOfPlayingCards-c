#ifndef GOPC_KLONDIKE_H
#define GOPC_KLONDIKE_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_KLONDIKE_DRAW1_NO_REDEAL        0x01
#define GOPC_RULE_KLONDIKE_DRAW1_UNLIMITED_REDEAL 0x02
#define GOPC_RULE_KLONDIKE_DRAW3_NO_REDEAL        0x03
#define GOPC_RULE_KLONDIKE_DRAW3_UNLIMITED_REDEAL 0x04

typedef struct klondike_state {
    gopc_state base;
} klondike_state;

_Static_assert(sizeof(klondike_state) == 55, "klondike_state must be 55 bytes");

typedef enum klondike_position_kind {
    GOPC_KLONDIKE_STOCK, GOPC_KLONDIKE_WASTE, GOPC_KLONDIKE_TABLEAU,
    GOPC_KLONDIKE_FOUNDATION
} klondike_position_kind;

typedef struct klondike_position {
    klondike_position_kind kind;
    uint8_t column, index, suit;
    bool face_up;
} klondike_position;

bool klondike_deal(const uint8_t *deck, size_t count, uint8_t rule, klondike_state *out_state);

/* All functions below require a valid Klondike state. */
bool klondike_get_position(const klondike_state *state, uint8_t card_id,
                           klondike_position *out_position);
uint8_t klondike_stock_count(const klondike_state *state);
bool klondike_waste_top(const klondike_state *state, uint8_t *out_card_id);
uint8_t klondike_tableau_count(const klondike_state *state, uint8_t column);
bool klondike_tableau_card_at(const klondike_state *state, uint8_t column, uint8_t index,
                             uint8_t *out_card_id, bool *out_face_up);
bool klondike_foundation_top(const klondike_state *state, uint8_t suit, uint8_t *out_card_id);

/* Each do function requires its matching can predicate to be true. */
bool klondike_can_draw(const klondike_state *state);
klondike_state klondike_do_draw(const klondike_state *state);
bool klondike_can_redeal(const klondike_state *state);
klondike_state klondike_do_redeal(const klondike_state *state);
bool klondike_can_move_to_foundation(const klondike_state *state, uint8_t card_id);
klondike_state klondike_do_move_to_foundation(const klondike_state *state, uint8_t card_id);
bool klondike_can_move_to_tableau(const klondike_state *state, uint8_t card_id, uint8_t dest_column);
klondike_state klondike_do_move_to_tableau(const klondike_state *state, uint8_t card_id, uint8_t dest_column);
bool klondike_is_won(const klondike_state *state);
bool klondike_is_lost(const klondike_state *state);

#endif
