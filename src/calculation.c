#include "gopc/calculation.h"
#include "gopc/card.h"
#include <string.h>

enum {
    CARDS = 52, COLUMNS = 4, TABLEAU_CAPACITY = 48,
    STOCK = 0xc0, WASTE = 0xf0, FOUNDATION = 0xf4
};

static uint8_t card_at(const calculation_state *s, uint8_t pos)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == pos)
            return id;
    return GOPC_CARD_INVALID;
}

bool calculation_deal(const uint8_t *deck, size_t count, uint8_t rule, calculation_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_CALCULATION_STANDARD)
        return false;
    calculation_state s;
    memset(s.base.position, GOPC_POSITION_OUTSIDE, sizeof s.base.position);
    s.base.rule = rule;
    bool seeded[COLUMNS] = {false};
    uint8_t remaining = 0;
    for (uint8_t i = 0; i < count; ++i) {
        uint8_t id = deck[i];
        if (id >= CARDS || s.base.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        uint8_t column = gopc_card_rank(id) - 1;
        if (column < COLUMNS && !seeded[column]) {
            s.base.position[id] = FOUNDATION + column;
            seeded[column] = true;
        } else {
            s.base.position[id] = remaining ? STOCK + remaining - 1 : WASTE;
            ++remaining;
        }
    }
    *out_state = s;
    return true;
}

uint8_t calculation_stock_count(const calculation_state *s)
{
    uint8_t n = 0;
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] >= STOCK && s->base.position[id] < WASTE)
            ++n;
    return n;
}

static bool read_at(const calculation_state *s, uint8_t pos, uint8_t *out_id)
{
    uint8_t id = card_at(s, pos);
    if (!out_id || id == GOPC_CARD_INVALID)
        return false;
    *out_id = id;
    return true;
}

bool calculation_waste_top(const calculation_state *s, uint8_t *out_id)
{
    return read_at(s, WASTE, out_id);
}

uint8_t calculation_tableau_count(const calculation_state *s, uint8_t column)
{
    if (column >= COLUMNS)
        return 0;
    uint8_t n = 0;
    for (uint8_t id = 0; id < CARDS; ++id) {
        uint8_t pos = s->base.position[id];
        if (pos < STOCK && pos % COLUMNS == column)
            ++n;
    }
    return n;
}

bool calculation_tableau_card_at(const calculation_state *s, uint8_t column, uint8_t index, uint8_t *out_id)
{
    return column < COLUMNS && index < TABLEAU_CAPACITY &&
           read_at(s, index * COLUMNS + column, out_id);
}

static uint8_t foundation_count(const calculation_state *s, uint8_t column)
{
    uint8_t n = 0;
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == FOUNDATION + column)
            ++n;
    return n;
}

static uint8_t rank_at(uint8_t column, uint8_t count)
{
    return ((column + 1) * count - 1) % 13 + 1;
}

bool calculation_get_position(const calculation_state *s, uint8_t id, calculation_position *out)
{
    if (!s || !out || id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id];
    calculation_position result = {0};
    if (pos < STOCK) {
        result.kind = GOPC_CALCULATION_TABLEAU;
        result.column = pos % COLUMNS;
        result.index = pos / COLUMNS;
    } else if (pos < WASTE) {
        result.kind = GOPC_CALCULATION_STOCK;
        result.index = pos - STOCK;
    } else if (pos == WASTE) {
        result.kind = GOPC_CALCULATION_WASTE;
    } else if (pos >= FOUNDATION && pos < FOUNDATION + COLUMNS) {
        result.kind = GOPC_CALCULATION_FOUNDATION;
        result.column = pos - FOUNDATION;
        while (rank_at(result.column, result.index + 1) != gopc_card_rank(id))
            ++result.index;
    } else {
        return false;
    }
    *out = result;
    return true;
}

bool calculation_foundation_top(const calculation_state *s, uint8_t column, uint8_t *out_id)
{
    if (!out_id || column >= COLUMNS)
        return false;
    uint8_t n = foundation_count(s, column);
    if (!n)
        return false;
    uint8_t first = (rank_at(column, n) - 1) * GOPC_SUIT_COUNT;
    for (uint8_t id = first; id < first + GOPC_SUIT_COUNT; ++id)
        if (s->base.position[id] == FOUNDATION + column) {
            *out_id = id;
            return true;
        }
    return false;
}

bool calculation_next_rank(const calculation_state *s, uint8_t column, uint8_t *out_rank)
{
    if (column >= COLUMNS || !out_rank)
        return false;
    uint8_t n = foundation_count(s, column);
    if (n == 13)
        return false;
    *out_rank = rank_at(column, n + 1);
    return true;
}

bool calculation_can_draw(const calculation_state *s)
{
    return card_at(s, WASTE) == GOPC_CARD_INVALID && card_at(s, STOCK) != GOPC_CARD_INVALID;
}

calculation_state calculation_do_draw(const calculation_state *s)
{
    calculation_state next = *s;
    next.base.position[card_at(s, STOCK + calculation_stock_count(s) - 1)] = WASTE;
    return next;
}

bool calculation_can_move_to_tableau(const calculation_state *s, uint8_t id, uint8_t column)
{
    return id < CARDS && column < COLUMNS && s->base.position[id] == WASTE;
}

calculation_state calculation_do_move_to_tableau(const calculation_state *s, uint8_t id, uint8_t column)
{
    calculation_state next = *s;
    next.base.position[id] = calculation_tableau_count(s, column) * COLUMNS + column;
    return next;
}

bool calculation_can_move_to_foundation(const calculation_state *s, uint8_t id, uint8_t column)
{
    uint8_t rank;
    if (id >= CARDS || !calculation_next_rank(s, column, &rank) || rank != gopc_card_rank(id))
        return false;
    uint8_t pos = s->base.position[id];
    return pos == WASTE || (pos < STOCK &&
           (pos + COLUMNS >= STOCK || card_at(s, pos + COLUMNS) == GOPC_CARD_INVALID));
}

calculation_state calculation_do_move_to_foundation(const calculation_state *s, uint8_t id, uint8_t column)
{
    calculation_state next = *s;
    next.base.position[id] = FOUNDATION + column;
    return next;
}

bool calculation_is_won(const calculation_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] < FOUNDATION)
            return false;
    return true;
}

bool calculation_is_lost(const calculation_state *s)
{
    if (card_at(s, STOCK) != GOPC_CARD_INVALID || card_at(s, WASTE) != GOPC_CARD_INVALID ||
        calculation_is_won(s))
        return false;
    for (uint8_t col = 0; col < COLUMNS; ++col) {
        uint8_t n = calculation_tableau_count(s, col), id;
        if (n && calculation_tableau_card_at(s, col, n - 1, &id))
            for (uint8_t dest = 0; dest < COLUMNS; ++dest)
                if (calculation_can_move_to_foundation(s, id, dest))
                    return false;
    }
    return true;
}
