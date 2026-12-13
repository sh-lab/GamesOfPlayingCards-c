#ifndef GOPC_FREECELL_H
#define GOPC_FREECELL_H

#include <stdbool.h>
#include "gopc/state.h"

#define GOPC_RULE_FREECELL_STANDARD 0x05

typedef struct freecell_state {
    gopc_state base;
} freecell_state;

_Static_assert(sizeof(freecell_state) == 55, "freecell_state must be 55 bytes");

typedef enum freecell_position_kind {
    GOPC_FREECELL_TABLEAU, GOPC_FREECELL_CELL, GOPC_FREECELL_FOUNDATION
} freecell_position_kind;

typedef struct freecell_position {
    freecell_position_kind kind;
    uint8_t column, index, cell, suit;
} freecell_position;

bool freecell_deal(const uint8_t *deck, size_t count, uint8_t rule, freecell_state *out_state);

/* All functions below require a valid FreeCell state. */
bool freecell_get_position(const freecell_state *state, uint8_t card_id,
                           freecell_position *out_position);
uint8_t freecell_tableau_count(const freecell_state *state, uint8_t column);
bool freecell_tableau_card_at(const freecell_state *state, uint8_t column, uint8_t index,
                             uint8_t *out_card_id);
bool freecell_cell_card(const freecell_state *state, uint8_t cell, uint8_t *out_card_id);
bool freecell_foundation_top(const freecell_state *state, uint8_t suit, uint8_t *out_card_id);

/* Each do function requires its matching can predicate to be true. */
bool freecell_can_move_to_cell(const freecell_state *state, uint8_t card_id);
freecell_state freecell_do_move_to_cell(const freecell_state *state, uint8_t card_id);
bool freecell_can_move_to_foundation(const freecell_state *state, uint8_t card_id);
freecell_state freecell_do_move_to_foundation(const freecell_state *state, uint8_t card_id);
bool freecell_can_move_to_tableau(const freecell_state *state, uint8_t card_id, uint8_t dest_column);
freecell_state freecell_do_move_to_tableau(const freecell_state *state, uint8_t card_id, uint8_t dest_column);
bool freecell_is_won(const freecell_state *state);
bool freecell_is_lost(const freecell_state *state);

#endif
