#include "gopc/freecell.h"
#include "gopc/card.h"
#include <string.h>

enum {
    CARDS = 52, COLUMNS = 8, CELLS = 4, MAX_HEIGHT = 19,
    CELL = 0xA0, FOUNDATION = 0xB0
};

static uint8_t card_at(const freecell_state *s, uint8_t pos)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == pos)
            return id;
    return GOPC_CARD_INVALID;
}

bool freecell_deal(const uint8_t *deck, size_t count, uint8_t rule, freecell_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_FREECELL_STANDARD)
        return false;
    freecell_state result;
    memset(result.base.position, GOPC_POSITION_OUTSIDE, sizeof result.base.position);
    result.base.rule = rule;
    size_t i = 0;
    for (uint8_t col = 0; col < COLUMNS; ++col) {
        for (uint8_t depth = 0; depth < (col < 4 ? 7 : 6); ++depth) {
            uint8_t id = deck[i++];
            if (id >= CARDS || result.base.position[id] != GOPC_POSITION_OUTSIDE)
                return false;
            result.base.position[id] = depth * COLUMNS + col;
        }
    }
    *out_state = result;
    return true;
}

bool freecell_get_position(const freecell_state *s, uint8_t id, freecell_position *out)
{
    if (!s || !out || id >= CARDS || s->base.position[id] == GOPC_POSITION_OUTSIDE)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos == FOUNDATION)
        *out = (freecell_position){.kind = GOPC_FREECELL_FOUNDATION, .suit = gopc_card_suit(id),
                                   .index = gopc_card_rank(id) - GOPC_RANK_A};
    else if (pos >= CELL)
        *out = (freecell_position){.kind = GOPC_FREECELL_CELL, .cell = pos - CELL};
    else
        *out = (freecell_position){.kind = GOPC_FREECELL_TABLEAU, .column = pos % COLUMNS,
                                   .index = pos / COLUMNS};
    return true;
}

uint8_t freecell_tableau_count(const freecell_state *s, uint8_t column)
{
    uint8_t n = 0;
    if (column < COLUMNS)
        for (uint8_t id = 0; id < CARDS; ++id) {
            uint8_t pos = s->base.position[id];
            if (pos < CELL && pos % COLUMNS == column)
                ++n;
        }
    return n;
}

static bool read_card(const freecell_state *s, uint8_t pos, uint8_t *out_id)
{
    uint8_t id = card_at(s, pos);
    if (!out_id || id == GOPC_CARD_INVALID)
        return false;
    *out_id = id;
    return true;
}

bool freecell_tableau_card_at(const freecell_state *s, uint8_t column, uint8_t index, uint8_t *out_id)
{
    return column < COLUMNS && index < MAX_HEIGHT && read_card(s, index * COLUMNS + column, out_id);
}

bool freecell_cell_card(const freecell_state *s, uint8_t cell, uint8_t *out_id)
{
    return cell < CELLS && read_card(s, CELL + cell, out_id);
}

bool freecell_foundation_top(const freecell_state *s, uint8_t suit, uint8_t *out_id)
{
    if (suit >= GOPC_SUIT_COUNT || !out_id)
        return false;
    for (int id = GOPC_CARD_SPADE_K + suit; id >= 0; id -= GOPC_SUIT_COUNT)
        if (s->base.position[id] == FOUNDATION) {
            *out_id = (uint8_t)id;
            return true;
        }
    return false;
}

static bool exposed_tableau(const freecell_state *s, uint8_t pos)
{
    return pos < CELL && card_at(s, pos + COLUMNS) == GOPC_CARD_INVALID;
}

static uint8_t first_empty_cell(const freecell_state *s)
{
    for (uint8_t pos = CELL; pos < CELL + CELLS; ++pos)
        if (card_at(s, pos) == GOPC_CARD_INVALID)
            return pos;
    return GOPC_POSITION_OUTSIDE;
}

bool freecell_can_move_to_cell(const freecell_state *s, uint8_t id)
{
    return id < CARDS && exposed_tableau(s, s->base.position[id]) &&
           first_empty_cell(s) != GOPC_POSITION_OUTSIDE;
}

freecell_state freecell_do_move_to_cell(const freecell_state *s, uint8_t id)
{
    freecell_state next = *s;
    next.base.position[id] = first_empty_cell(s);
    return next;
}

bool freecell_can_move_to_foundation(const freecell_state *s, uint8_t id)
{
    if (id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id];
    return ((pos >= CELL && pos < CELL + CELLS) || exposed_tableau(s, pos)) &&
           (gopc_card_rank(id) == GOPC_RANK_A || s->base.position[id - GOPC_SUIT_COUNT] == FOUNDATION);
}

freecell_state freecell_do_move_to_foundation(const freecell_state *s, uint8_t id)
{
    freecell_state next = *s;
    next.base.position[id] = FOUNDATION;
    return next;
}

static bool can_stack(uint8_t upper, uint8_t lower)
{
    return gopc_card_color(upper) != gopc_card_color(lower) &&
           gopc_card_rank(upper) + 1 == gopc_card_rank(lower);
}

static unsigned move_limit(const freecell_state *s, uint8_t dest)
{
    unsigned limit = 1;
    for (uint8_t cell = 0; cell < CELLS; ++cell)
        if (card_at(s, CELL + cell) == GOPC_CARD_INVALID)
            ++limit;
    for (uint8_t col = 0; col < COLUMNS; ++col)
        if (col != dest && card_at(s, col) == GOPC_CARD_INVALID)
            limit *= 2;
    return limit;
}

bool freecell_can_move_to_tableau(const freecell_state *s, uint8_t id, uint8_t dest)
{
    if (id >= CARDS || dest >= COLUMNS)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos >= CELL + CELLS || (pos < CELL && pos % COLUMNS == dest))
        return false;
    uint8_t height = freecell_tableau_count(s, dest);
    if (height && !can_stack(id, card_at(s, (height - 1) * COLUMNS + dest)))
        return false;
    if (pos >= CELL)
        return true;

    unsigned length = 1;
    for (uint8_t above; (above = card_at(s, pos + COLUMNS)) != GOPC_CARD_INVALID; pos += COLUMNS) {
        if (!can_stack(above, id))
            return false;
        id = above;
        ++length;
    }
    return length == 1 || length <= move_limit(s, dest);
}

freecell_state freecell_do_move_to_tableau(const freecell_state *s, uint8_t id, uint8_t dest)
{
    freecell_state next = *s;
    uint8_t src = s->base.position[id];
    uint8_t base = freecell_tableau_count(s, dest) * COLUMNS + dest;
    if (src >= CELL) {
        next.base.position[id] = base;
    } else {
        for (uint8_t i = 0; i < CARDS; ++i) {
            uint8_t pos = s->base.position[i];
            if (pos < CELL && pos >= src && pos % COLUMNS == src % COLUMNS)
                next.base.position[i] = base + (pos - src);
        }
    }
    return next;
}

bool freecell_is_won(const freecell_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] != FOUNDATION)
            return false;
    return true;
}

bool freecell_is_lost(const freecell_state *s)
{
    if (freecell_is_won(s))
        return false;
    for (uint8_t id = 0; id < CARDS; ++id) {
        if (freecell_can_move_to_cell(s, id) || freecell_can_move_to_foundation(s, id))
            return false;
        for (uint8_t col = 0; col < COLUMNS; ++col)
            if (freecell_can_move_to_tableau(s, id, col))
                return false;
    }
    return true;
}
