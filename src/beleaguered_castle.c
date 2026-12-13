#include "gopc/beleaguered_castle.h"
#include "gopc/card.h"
#include <string.h>

enum { CARDS = 52, COLUMNS = 8, MAX_HEIGHT = 17, FOUNDATION = 0xB0 };

bool beleaguered_castle_deal(const uint8_t *deck, size_t count, uint8_t rule, beleaguered_castle_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_BELEAGUERED_CASTLE_STANDARD)
        return false;
    beleaguered_castle_state result;
    memset(result.base.position, GOPC_POSITION_OUTSIDE, sizeof result.base.position);
    result.base.rule = rule;
    uint8_t n = 0;
    for (size_t i = 0; i < count; ++i) {
        uint8_t id = deck[i];
        if (id >= CARDS || result.base.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        if (gopc_card_rank(id) == GOPC_RANK_A)
            result.base.position[id] = FOUNDATION;
        else {
            result.base.position[id] = (n % 6) * COLUMNS + n / 6;
            ++n;
        }
    }
    *out_state = result;
    return true;
}

static uint8_t card_at(const beleaguered_castle_state *s, uint8_t pos)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == pos)
            return id;
    return GOPC_CARD_INVALID;
}

bool beleaguered_castle_get_position(const beleaguered_castle_state *s, uint8_t id, beleaguered_castle_position *out)
{
    if (!s || !out || id >= CARDS || s->base.position[id] == GOPC_POSITION_OUTSIDE)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos == FOUNDATION)
        *out = (beleaguered_castle_position){.kind = GOPC_BELEAGUERED_CASTLE_FOUNDATION,
            .suit = gopc_card_suit(id), .index = gopc_card_rank(id) - GOPC_RANK_A};
    else
        *out = (beleaguered_castle_position){.kind = GOPC_BELEAGUERED_CASTLE_TABLEAU,
            .column = pos % COLUMNS, .index = pos / COLUMNS};
    return true;
}

uint8_t beleaguered_castle_tableau_count(const beleaguered_castle_state *s, uint8_t column)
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

bool beleaguered_castle_tableau_card_at(const beleaguered_castle_state *s, uint8_t column, uint8_t index,
                                        uint8_t *out_id)
{
    if (column >= COLUMNS || index >= MAX_HEIGHT || !out_id)
        return false;
    uint8_t id = card_at(s, index * COLUMNS + column);
    if (id == GOPC_CARD_INVALID)
        return false;
    *out_id = id;
    return true;
}

bool beleaguered_castle_foundation_top(const beleaguered_castle_state *s, uint8_t suit, uint8_t *out_id)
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

static bool exposed(const beleaguered_castle_state *s, uint8_t id)
{
    return id < CARDS && s->base.position[id] < FOUNDATION &&
           card_at(s, s->base.position[id] + COLUMNS) == GOPC_CARD_INVALID;
}

bool beleaguered_castle_can_move_to_foundation(const beleaguered_castle_state *s, uint8_t id)
{
    return exposed(s, id) && id >= GOPC_SUIT_COUNT && s->base.position[id - GOPC_SUIT_COUNT] == FOUNDATION;
}

beleaguered_castle_state beleaguered_castle_do_move_to_foundation(const beleaguered_castle_state *s, uint8_t id)
{
    beleaguered_castle_state next = *s;
    next.base.position[id] = FOUNDATION;
    return next;
}

bool beleaguered_castle_can_move_to_tableau(const beleaguered_castle_state *s, uint8_t id, uint8_t dest)
{
    if (dest >= COLUMNS || !exposed(s, id) || s->base.position[id] % COLUMNS == dest)
        return false;
    uint8_t height = beleaguered_castle_tableau_count(s, dest);
    return !height || gopc_card_rank(id) + 1 == gopc_card_rank(card_at(s, (height - 1) * COLUMNS + dest));
}

beleaguered_castle_state beleaguered_castle_do_move_to_tableau(const beleaguered_castle_state *s, uint8_t id, uint8_t dest)
{
    beleaguered_castle_state next = *s;
    next.base.position[id] = beleaguered_castle_tableau_count(s, dest) * COLUMNS + dest;
    return next;
}

bool beleaguered_castle_is_won(const beleaguered_castle_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] != FOUNDATION)
            return false;
    return true;
}

bool beleaguered_castle_is_lost(const beleaguered_castle_state *s)
{
    if (beleaguered_castle_is_won(s))
        return false;
    for (uint8_t src = 0; src < COLUMNS; ++src) {
        uint8_t height = beleaguered_castle_tableau_count(s, src);
        if (!height)
            return false; /* Any other column's top can move here. */
        uint8_t id = card_at(s, (height - 1) * COLUMNS + src);
        if (beleaguered_castle_can_move_to_foundation(s, id))
            return false;
        for (uint8_t dest = 0; dest < COLUMNS; ++dest)
            if (beleaguered_castle_can_move_to_tableau(s, id, dest))
                return false;
    }
    return true;
}
