#include "gopc/simple_simon.h"
#include "gopc/card.h"
#include <string.h>

enum { CARDS = 52, COLUMNS = 10, MAX_HEIGHT = 20, FOUNDATION = 0xD0 };

bool simple_simon_deal(const uint8_t *deck, size_t count, uint8_t rule, simple_simon_state *out_state)
{
    static const uint8_t heights[COLUMNS] = {8, 8, 8, 7, 6, 5, 4, 3, 2, 1};
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_SIMPLE_SIMON_STANDARD)
        return false;
    simple_simon_state result;
    memset(result.base.position, GOPC_POSITION_OUTSIDE, sizeof result.base.position);
    result.base.rule = rule;
    size_t i = 0;
    for (uint8_t col = 0; col < COLUMNS; ++col)
        for (uint8_t depth = 0; depth < heights[col]; ++depth) {
            uint8_t id = deck[i++];
            if (id >= CARDS || result.base.position[id] != GOPC_POSITION_OUTSIDE)
                return false;
            result.base.position[id] = depth * COLUMNS + col;
        }
    *out_state = result;
    return true;
}

bool simple_simon_get_position(const simple_simon_state *s, uint8_t id, simple_simon_position *out)
{
    if (!s || !out || id >= CARDS || s->base.position[id] == GOPC_POSITION_OUTSIDE)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos == FOUNDATION)
        *out = (simple_simon_position){.kind = GOPC_SIMPLE_SIMON_FOUNDATION, .suit = gopc_card_suit(id),
                                       .index = GOPC_RANK_K - gopc_card_rank(id)};
    else
        *out = (simple_simon_position){.kind = GOPC_SIMPLE_SIMON_TABLEAU, .column = pos % COLUMNS,
                                       .index = pos / COLUMNS};
    return true;
}

uint8_t simple_simon_tableau_count(const simple_simon_state *s, uint8_t column)
{
    uint8_t n = 0;
    if (column < COLUMNS)
        for (uint8_t id = 0; id < CARDS; ++id) {
            uint8_t pos = s->base.position[id];
            if (pos < FOUNDATION && pos % COLUMNS == column)
                ++n;
        }
    return n;
}

bool simple_simon_tableau_card_at(const simple_simon_state *s, uint8_t column, uint8_t index, uint8_t *out_id)
{
    if (column >= COLUMNS || index >= MAX_HEIGHT || !out_id)
        return false;
    uint8_t pos = index * COLUMNS + column;
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == pos) {
            *out_id = id;
            return true;
        }
    return false;
}

bool simple_simon_is_suit_complete(const simple_simon_state *s, uint8_t suit)
{
    if (suit >= GOPC_SUIT_COUNT)
        return false;
    for (uint8_t id = suit; id < CARDS; id += GOPC_SUIT_COUNT)
        if (s->base.position[id] != FOUNDATION)
            return false;
    return true;
}

/* A suited run has only one possible card at each successive depth. */
static bool is_run(const simple_simon_state *s, uint8_t id, uint8_t length)
{
    if (length > gopc_card_rank(id))
        return false;
    uint8_t base = s->base.position[id];
    for (uint8_t i = 1; i < length; ++i)
        if (s->base.position[id - i * GOPC_SUIT_COUNT] != base + i * COLUMNS)
            return false;
    return true;
}

static uint8_t suffix_length(const simple_simon_state *s, uint8_t pos)
{
    return simple_simon_tableau_count(s, pos % COLUMNS) - pos / COLUMNS;
}

bool simple_simon_can_move_to_foundation(const simple_simon_state *s, uint8_t id)
{
    return id < CARDS && gopc_card_rank(id) == GOPC_RANK_K && s->base.position[id] < FOUNDATION &&
           suffix_length(s, s->base.position[id]) == GOPC_RANK_K && is_run(s, id, GOPC_RANK_K);
}

simple_simon_state simple_simon_do_move_to_foundation(const simple_simon_state *s, uint8_t id)
{
    simple_simon_state next = *s;
    for (uint8_t card = gopc_card_suit(id); card < CARDS; card += GOPC_SUIT_COUNT)
        next.base.position[card] = FOUNDATION;
    return next;
}

bool simple_simon_can_move_to_tableau(const simple_simon_state *s, uint8_t id, uint8_t dest)
{
    if (id >= CARDS || dest >= COLUMNS)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos >= FOUNDATION || pos % COLUMNS == dest)
        return false;
    uint8_t height = simple_simon_tableau_count(s, dest), top;
    if (height && (!simple_simon_tableau_card_at(s, dest, height - 1, &top) ||
                   gopc_card_rank(id) + 1 != gopc_card_rank(top)))
        return false;
    return is_run(s, id, suffix_length(s, pos));
}

simple_simon_state simple_simon_do_move_to_tableau(const simple_simon_state *s, uint8_t id, uint8_t dest)
{
    simple_simon_state next = *s;
    uint8_t base = simple_simon_tableau_count(s, dest) * COLUMNS + dest;
    uint8_t length = suffix_length(s, s->base.position[id]);
    for (uint8_t i = 0; i < length; ++i)
        next.base.position[id - i * GOPC_SUIT_COUNT] = base + i * COLUMNS;
    return next;
}

bool simple_simon_is_won(const simple_simon_state *s)
{
    for (uint8_t suit = 0; suit < GOPC_SUIT_COUNT; ++suit)
        if (!simple_simon_is_suit_complete(s, suit))
            return false;
    return true;
}

bool simple_simon_is_lost(const simple_simon_state *s)
{
    if (simple_simon_is_won(s))
        return false;
    for (uint8_t id = 0; id < CARDS; ++id) {
        if (simple_simon_can_move_to_foundation(s, id))
            return false;
        for (uint8_t dest = 0; dest < COLUMNS; ++dest)
            if (simple_simon_can_move_to_tableau(s, id, dest))
                return false;
    }
    return true;
}
