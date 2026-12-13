#ifndef GOPC_GOLF_H
#define GOPC_GOLF_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_GOLF_NO_LOOP 0x06
#define GOPC_RULE_GOLF_LOOP    0x07

typedef struct golf_state {
    gopc_state base;
} golf_state;

_Static_assert(sizeof(golf_state) == 55, "golf_state must be 55 bytes");

typedef enum golf_position_kind {
    GOPC_GOLF_TABLEAU, GOPC_GOLF_STOCK, GOPC_GOLF_HAND
} golf_position_kind;

typedef struct golf_position {
    golf_position_kind kind;
    uint8_t column, index;
} golf_position;

bool golf_deal(const uint8_t *deck, size_t count, uint8_t rule, golf_state *out_state);

/* All functions below require a valid Golf state. */
bool golf_get_position(const golf_state *state, uint8_t card_id, golf_position *out_position);
uint8_t golf_stock_count(const golf_state *state);
bool golf_hand_top(const golf_state *state, uint8_t *out_id);
uint8_t golf_tableau_count(const golf_state *state, uint8_t column);
bool golf_tableau_card_at(const golf_state *state, uint8_t column, uint8_t index, uint8_t *out_id);

/* Each do function requires its matching can predicate to be true. */
bool golf_can_draw(const golf_state *state);
golf_state golf_do_draw(const golf_state *state);
bool golf_can_move_to_hand(const golf_state *state, uint8_t card_id);
golf_state golf_do_move_to_hand(const golf_state *state, uint8_t card_id);
bool golf_is_won(const golf_state *state);
bool golf_is_lost(const golf_state *state);

#endif
