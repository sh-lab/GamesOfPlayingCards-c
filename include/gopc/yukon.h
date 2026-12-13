#ifndef GOPC_YUKON_H
#define GOPC_YUKON_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_YUKON_STANDARD 0x0A

typedef struct yukon_state {
    gopc_state base;
} yukon_state;

_Static_assert(sizeof(yukon_state) == 55, "yukon_state must be 55 bytes");

typedef enum yukon_position_kind {
    GOPC_YUKON_TABLEAU, GOPC_YUKON_FOUNDATION
} yukon_position_kind;

typedef struct yukon_position {
    yukon_position_kind kind;
    uint8_t column, index, suit;
    bool face_up;
} yukon_position;

bool yukon_deal(const uint8_t *deck, size_t count, uint8_t rule, yukon_state *out_state);

/* All functions below require a valid Yukon state. */
bool yukon_get_position(const yukon_state *state, uint8_t card_id,
                        yukon_position *out_position);
uint8_t yukon_tableau_count(const yukon_state *state, uint8_t column);
bool yukon_tableau_card_at(const yukon_state *state, uint8_t column, uint8_t index,
                           uint8_t *out_id, bool *out_face_up);
bool yukon_foundation_top(const yukon_state *state, uint8_t suit, uint8_t *out_id);
bool yukon_is_safe_to_move_to_foundation(const yukon_state *state, uint8_t card_id);

/* Each do function requires its matching can predicate to be true. */
bool yukon_can_open(const yukon_state *state, uint8_t card_id);
yukon_state yukon_do_open(const yukon_state *state, uint8_t card_id);
bool yukon_can_move_to_foundation(const yukon_state *state, uint8_t card_id);
yukon_state yukon_do_move_to_foundation(const yukon_state *state, uint8_t card_id);
bool yukon_can_move_to_tableau(const yukon_state *state, uint8_t card_id, uint8_t dest_column);
yukon_state yukon_do_move_to_tableau(const yukon_state *state, uint8_t card_id, uint8_t dest_column);
bool yukon_is_won(const yukon_state *state);
bool yukon_is_lost(const yukon_state *state);

#endif
