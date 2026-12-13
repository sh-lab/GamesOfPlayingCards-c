#include "gopc/canfield.h"
#include "gopc/card.h"
#include <string.h>

enum {
    CARDS = 52, COLUMNS = 4, RESERVE_SIZE = 13, STOCK_SIZE = 34,
    TABLEAU = 0x40, RESERVE = 0x50, STOCK = 0x60, WASTE = 0x90,
    BASE = 0xc0, FOUNDATION = 0xc1
};

static uint8_t card_at(const canfield_state *s, uint8_t pos)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == pos)
            return id;
    return GOPC_CARD_INVALID;
}

static uint8_t count_range(const canfield_state *s, uint8_t base, uint8_t size)
{
    uint8_t n = 0;
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] >= base && s->base.position[id] < base + size)
            ++n;
    return n;
}

bool canfield_deal(const uint8_t *deck, size_t count, uint8_t rule, canfield_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_CANFIELD_STANDARD)
        return false;
    canfield_state s;
    memset(s.base.position, GOPC_POSITION_OUTSIDE, sizeof s.base.position);
    s.base.rule = rule;
    for (uint8_t i = 0; i < count; ++i) {
        uint8_t id = deck[i];
        if (id >= CARDS || s.base.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        if (i < RESERVE_SIZE)
            s.base.position[id] = RESERVE + i;
        else if (i == RESERVE_SIZE)
            s.base.position[id] = BASE;
        else if (i < CARDS - STOCK_SIZE)
            s.base.position[id] = TABLEAU + i - RESERVE_SIZE - 1;
        else
            s.base.position[id] = STOCK + i - (CARDS - STOCK_SIZE);
    }
    *out_state = s;
    return true;
}

uint8_t canfield_stock_count(const canfield_state *s)
{
    return count_range(s, STOCK, STOCK_SIZE);
}

uint8_t canfield_waste_count(const canfield_state *s)
{
    return count_range(s, WASTE, STOCK_SIZE);
}

uint8_t canfield_reserve_count(const canfield_state *s)
{
    return count_range(s, RESERVE, RESERVE_SIZE);
}

static bool pile_top(const canfield_state *s, uint8_t base, uint8_t n, uint8_t *out_id)
{
    if (!n || !out_id)
        return false;
    *out_id = card_at(s, base + n - 1);
    return true;
}

bool canfield_waste_top(const canfield_state *s, uint8_t *out_id)
{
    return pile_top(s, WASTE, canfield_waste_count(s), out_id);
}

bool canfield_reserve_top(const canfield_state *s, uint8_t *out_id)
{
    return pile_top(s, RESERVE, canfield_reserve_count(s), out_id);
}

uint8_t canfield_tableau_count(const canfield_state *s, uint8_t column)
{
    if (column >= COLUMNS)
        return 0;
    uint8_t n = 0;
    for (uint8_t id = card_at(s, TABLEAU + column); id != GOPC_CARD_INVALID; id = card_at(s, id))
        ++n;
    return n;
}

bool canfield_tableau_card_at(const canfield_state *s, uint8_t column, uint8_t index, uint8_t *out_id)
{
    if (!out_id || column >= COLUMNS)
        return false;
    uint8_t id = card_at(s, TABLEAU + column);
    while (id != GOPC_CARD_INVALID && index) {
        id = card_at(s, id);
        --index;
    }
    if (id == GOPC_CARD_INVALID)
        return false;
    *out_id = id;
    return true;
}

uint8_t canfield_foundation_base_rank(const canfield_state *s)
{
    return gopc_card_rank(card_at(s, BASE));
}

static uint8_t foundation_count(const canfield_state *s, uint8_t suit)
{
    uint8_t n = 0;
    for (uint8_t id = suit; id < CARDS; id += GOPC_SUIT_COUNT)
        if (s->base.position[id] == BASE || s->base.position[id] == FOUNDATION)
            ++n;
    return n;
}

bool canfield_foundation_top(const canfield_state *s, uint8_t suit, uint8_t *out_id)
{
    if (!out_id || suit >= GOPC_SUIT_COUNT)
        return false;
    uint8_t n = foundation_count(s, suit);
    if (!n)
        return false;
    uint8_t rank_index = (canfield_foundation_base_rank(s) + n - 2) % 13;
    *out_id = rank_index * GOPC_SUIT_COUNT + suit;
    return true;
}

bool canfield_can_draw(const canfield_state *s)
{
    return card_at(s, STOCK) != GOPC_CARD_INVALID;
}

canfield_state canfield_do_draw(const canfield_state *s)
{
    canfield_state next = *s;
    uint8_t stock = canfield_stock_count(s), waste = canfield_waste_count(s);
    for (unsigned i = 0; i < 3 && stock; ++i)
        next.base.position[card_at(s, STOCK + --stock)] = WASTE + waste++;
    return next;
}

bool canfield_can_redeal(const canfield_state *s)
{
    return !canfield_can_draw(s) && card_at(s, WASTE) != GOPC_CARD_INVALID;
}

canfield_state canfield_do_redeal(const canfield_state *s)
{
    canfield_state next = *s;
    uint8_t n = canfield_waste_count(s);
    for (uint8_t id = 0; id < CARDS; ++id) {
        uint8_t pos = s->base.position[id];
        if (pos >= WASTE && pos < WASTE + n)
            next.base.position[id] = STOCK + n - 1 - (pos - WASTE);
    }
    return next;
}

static bool pile_tip(const canfield_state *s, uint8_t pos)
{
    return ((pos >= RESERVE && pos < RESERVE + RESERVE_SIZE) ||
            (pos >= WASTE && pos < WASTE + STOCK_SIZE)) && card_at(s, pos + 1) == GOPC_CARD_INVALID;
}

static bool tableau_bottom(uint8_t pos)
{
    return pos >= TABLEAU && pos < TABLEAU + COLUMNS;
}

bool canfield_get_position(const canfield_state *s, uint8_t id, canfield_position *out)
{
    if (!s || !out || id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id];
    canfield_position result = {0};
    if (pos < CARDS || tableau_bottom(pos)) {
        result.kind = GOPC_CANFIELD_TABLEAU;
        while (pos < CARDS) {
            ++result.index;
            pos = s->base.position[pos];
        }
        result.column = pos - TABLEAU;
    } else if (pos >= RESERVE && pos < RESERVE + RESERVE_SIZE) {
        result.kind = GOPC_CANFIELD_RESERVE;
        result.index = pos - RESERVE;
    } else if (pos >= STOCK && pos < STOCK + STOCK_SIZE) {
        result.kind = GOPC_CANFIELD_STOCK;
        result.index = pos - STOCK;
    } else if (pos >= WASTE && pos < WASTE + STOCK_SIZE) {
        result.kind = GOPC_CANFIELD_WASTE;
        result.index = pos - WASTE;
    } else if (pos == BASE || pos == FOUNDATION) {
        result.kind = GOPC_CANFIELD_FOUNDATION;
        result.suit = gopc_card_suit(id);
        result.index = (gopc_card_rank(id) + 13 - canfield_foundation_base_rank(s)) % 13;
    } else {
        return false;
    }
    *out = result;
    return true;
}

bool canfield_can_move_to_foundation(const canfield_state *s, uint8_t id)
{
    if (id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id];
    if (!pile_tip(s, pos) &&
        !((pos < CARDS || tableau_bottom(pos)) && card_at(s, id) == GOPC_CARD_INVALID))
        return false;
    uint8_t n = foundation_count(s, gopc_card_suit(id));
    return n < 13 && gopc_card_rank(id) == (canfield_foundation_base_rank(s) - 1 + n) % 13 + 1;
}

static void refill(canfield_state *s)
{
    uint8_t n = canfield_reserve_count(s);
    for (uint8_t col = 0; col < COLUMNS && n; ++col)
        if (card_at(s, TABLEAU + col) == GOPC_CARD_INVALID)
            s->base.position[card_at(s, RESERVE + --n)] = TABLEAU + col;
}

canfield_state canfield_do_move_to_foundation(const canfield_state *s, uint8_t id)
{
    canfield_state next = *s;
    next.base.position[id] = FOUNDATION;
    refill(&next);
    return next;
}

static bool stacks(uint8_t upper, uint8_t lower)
{
    return gopc_card_color(upper) != gopc_card_color(lower) &&
           gopc_card_rank(upper) % 13 + 1 == gopc_card_rank(lower);
}

/* Return the position of a new tip: either the empty column or its last card ID. */
static uint8_t attachment(const canfield_state *s, uint8_t column)
{
    uint8_t pos = TABLEAU + column;
    for (uint8_t id = card_at(s, pos); id != GOPC_CARD_INVALID; id = card_at(s, pos))
        pos = id;
    return pos;
}

bool canfield_can_move_to_tableau(const canfield_state *s, uint8_t id, uint8_t column)
{
    if (id >= CARDS || column >= COLUMNS)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos < CARDS || tableau_bottom(pos)) {
        uint8_t bottom = pos;
        while (bottom < CARDS)
            bottom = s->base.position[bottom];
        if (bottom == TABLEAU + column)
            return false;
        uint8_t lower = id;
        for (uint8_t upper = card_at(s, lower); upper != GOPC_CARD_INVALID; upper = card_at(s, lower)) {
            if (pos != bottom || !stacks(upper, lower))
                return false;
            lower = upper;
        }
    } else if (!pile_tip(s, pos)) {
        return false;
    }
    uint8_t dest = attachment(s, column);
    return tableau_bottom(dest) ? canfield_reserve_count(s) == 0 : stacks(id, dest);
}

canfield_state canfield_do_move_to_tableau(const canfield_state *s, uint8_t id, uint8_t column)
{
    canfield_state next = *s;
    next.base.position[id] = attachment(s, column);
    refill(&next);
    return next;
}

bool canfield_is_won(const canfield_state *s)
{
    return count_range(s, BASE, 2) == CARDS;
}

static bool has_move(const canfield_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id) {
        if (canfield_can_move_to_foundation(s, id))
            return true;
        for (uint8_t col = 0; col < COLUMNS; ++col)
            if (canfield_can_move_to_tableau(s, id, col))
                return true;
    }
    return false;
}

bool canfield_is_lost(const canfield_state *s)
{
    if (canfield_is_won(s))
        return false;
    canfield_state trial = *s;
    bool redealt = false;
    for (;;) {
        if (has_move(&trial))
            return false;
        if (canfield_can_draw(&trial)) {
            trial = canfield_do_draw(&trial);
        } else if (!redealt && canfield_can_redeal(&trial)) {
            trial = canfield_do_redeal(&trial);
            redealt = true;
        } else {
            return true;
        }
    }
}
