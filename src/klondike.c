#include "gopc/klondike.h"
#include "gopc/card.h"
#include <string.h>

enum {
    CARDS = 52, COLUMNS = 7, STOCK_CAPACITY = 24,
    STOCK = 0x00, WASTE = 0x20, HIDDEN = 0x40, FACE_UP = 0x80,
    FOUNDATION = 0x90
};

static uint8_t hidden_base(uint8_t column)
{
    return HIDDEN + 8 * column;
}

static bool is_face_up(uint8_t pos)
{
    return pos >= FACE_UP && pos < FACE_UP + COLUMNS;
}

static uint8_t card_at(const gopc_state *s, uint8_t pos)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->position[id] == pos)
            return id;
    return GOPC_CARD_INVALID;
}

static uint8_t count_range(const gopc_state *s, uint8_t base, uint8_t span)
{
    uint8_t n = 0;
    for (uint8_t id = 0; id < CARDS; ++id) {
        uint8_t pos = s->position[id];
        if (pos >= base && pos < base + span)
            ++n;
    }
    return n;
}

bool klondike_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state)
{
    if (!deck || !out_state || count != CARDS ||
        rule < GOPC_RULE_KLONDIKE_DRAW1_NO_REDEAL || rule > GOPC_RULE_KLONDIKE_DRAW3_UNLIMITED_REDEAL)
        return false;

    gopc_state result;
    memset(result.position, GOPC_POSITION_OUTSIDE, sizeof result.position);
    result.rule = rule;
    uint8_t column = 0, depth = 0;
    for (uint8_t i = 0; i < CARDS; ++i) {
        uint8_t id = deck[i];
        if (id >= CARDS || result.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        if (column == COLUMNS) {
            result.position[id] = STOCK + i - (CARDS - STOCK_CAPACITY);
        } else if (depth == column) {
            result.position[id] = FACE_UP + column++;
            depth = 0;
        } else {
            result.position[id] = hidden_base(column) + depth++;
        }
    }
    *out_state = result;
    return true;
}

uint8_t klondike_stock_count(const gopc_state *s)
{
    return count_range(s, STOCK, STOCK_CAPACITY);
}

bool klondike_get_position(const gopc_state *s, uint8_t id, klondike_position *out)
{
    if (!s || !out || id >= CARDS)
        return false;
    uint8_t pos = s->position[id];
    klondike_position result = {0};
    if (pos < STOCK + STOCK_CAPACITY) {
        result.kind = GOPC_KLONDIKE_STOCK;
        result.index = pos - STOCK;
    } else if (pos >= WASTE && pos < WASTE + STOCK_CAPACITY) {
        result.kind = GOPC_KLONDIKE_WASTE;
        result.index = pos - WASTE;
    } else if (pos >= HIDDEN && pos < hidden_base(COLUMNS)) {
        result.kind = GOPC_KLONDIKE_TABLEAU;
        result.column = (pos - HIDDEN) / 8;
        result.index = (pos - HIDDEN) % 8;
    } else if (is_face_up(pos)) {
        result.kind = GOPC_KLONDIKE_TABLEAU;
        result.face_up = true;
        result.column = pos - FACE_UP;
        result.index = count_range(s, hidden_base(result.column), result.column);
        /* Within a valid column, larger face-up IDs have larger ranks. */
        for (uint8_t card = id + 1; card < CARDS; ++card)
            if (s->position[card] == pos)
                ++result.index;
    } else if (pos == FOUNDATION) {
        result.kind = GOPC_KLONDIKE_FOUNDATION;
        result.index = gopc_card_rank(id) - 1;
        result.suit = gopc_card_suit(id);
    } else {
        return false;
    }
    *out = result;
    return true;
}

bool klondike_waste_top(const gopc_state *s, uint8_t *id)
{
    uint8_t n = count_range(s, WASTE, STOCK_CAPACITY);
    if (!id || !n)
        return false;
    *id = card_at(s, WASTE + n - 1);
    return true;
}

uint8_t klondike_tableau_count(const gopc_state *s, uint8_t column)
{
    if (column >= COLUMNS)
        return 0;
    return count_range(s, hidden_base(column), column) + count_range(s, FACE_UP + column, 1);
}

bool klondike_tableau_card_at(const gopc_state *s, uint8_t column, uint8_t index,
                             uint8_t *id, bool *face_up)
{
    if (column >= COLUMNS || !id || !face_up)
        return false;
    uint8_t base = hidden_base(column);
    uint8_t hidden = count_range(s, base, column);
    if (index < hidden) {
        *id = card_at(s, base + index);
        *face_up = false;
        return true;
    }
    index -= hidden;
    /* Descending ID order gives descending rank within this column. */
    for (int card = CARDS - 1; card >= 0; --card) {
        if (s->position[card] == FACE_UP + column && index-- == 0) {
            *id = (uint8_t)card;
            *face_up = true;
            return true;
        }
    }
    return false;
}

bool klondike_foundation_top(const gopc_state *s, uint8_t suit, uint8_t *id)
{
    if (suit >= GOPC_SUIT_COUNT || !id)
        return false;
    for (int card = GOPC_CARD_SPADE_K + suit; card >= 0; card -= GOPC_SUIT_COUNT) {
        if (s->position[card] == FOUNDATION) {
            *id = (uint8_t)card;
            return true;
        }
    }
    return false;
}

bool klondike_can_draw(const gopc_state *s)
{
    return card_at(s, STOCK) != GOPC_CARD_INVALID;
}

gopc_state klondike_do_draw(const gopc_state *s)
{
    gopc_state next = *s;
    uint8_t stock = klondike_stock_count(s);
    uint8_t waste = count_range(s, WASTE, STOCK_CAPACITY);
    unsigned limit = (s->rule == GOPC_RULE_KLONDIKE_DRAW3_NO_REDEAL ||
                      s->rule == GOPC_RULE_KLONDIKE_DRAW3_UNLIMITED_REDEAL) ? 3 : 1;
    for (unsigned i = 0; i < limit && stock; ++i)
        next.position[card_at(s, STOCK + --stock)] = WASTE + waste++;
    return next;
}

bool klondike_can_redeal(const gopc_state *s)
{
    return (s->rule == GOPC_RULE_KLONDIKE_DRAW1_UNLIMITED_REDEAL ||
            s->rule == GOPC_RULE_KLONDIKE_DRAW3_UNLIMITED_REDEAL) &&
           !klondike_can_draw(s) && card_at(s, WASTE) != GOPC_CARD_INVALID;
}

gopc_state klondike_do_redeal(const gopc_state *s)
{
    gopc_state next = *s;
    uint8_t n = count_range(s, WASTE, STOCK_CAPACITY);
    for (uint8_t id = 0; id < CARDS; ++id) {
        uint8_t pos = s->position[id];
        if (pos >= WASTE && pos < WASTE + n)
            next.position[id] = STOCK + n - 1 - (pos - WASTE);
    }
    return next;
}

static bool is_waste_top(const gopc_state *s, uint8_t id)
{
    uint8_t pos = s->position[id];
    return pos >= WASTE && pos < WASTE + STOCK_CAPACITY && card_at(s, pos + 1) == GOPC_CARD_INVALID;
}

static void reveal_exposed(gopc_state *s, uint8_t source)
{
    if (!is_face_up(source) || card_at(s, source) != GOPC_CARD_INVALID)
        return;
    uint8_t column = source - FACE_UP;
    uint8_t base = hidden_base(column);
    uint8_t n = count_range(s, base, column);
    if (n)
        s->position[card_at(s, base + n - 1)] = source;
}

bool klondike_can_move_to_foundation(const gopc_state *s, uint8_t id)
{
    if (id >= CARDS ||
        (gopc_card_rank(id) != GOPC_RANK_A && s->position[id - GOPC_SUIT_COUNT] != FOUNDATION))
        return false;
    uint8_t pos = s->position[id];
    /* The lowest ID at a face-up position is the tip. */
    return (is_face_up(pos) && card_at(s, pos) == id) || is_waste_top(s, id);
}

gopc_state klondike_do_move_to_foundation(const gopc_state *s, uint8_t id)
{
    gopc_state next = *s;
    next.position[id] = FOUNDATION;
    reveal_exposed(&next, s->position[id]);
    return next;
}

bool klondike_can_move_to_tableau(const gopc_state *s, uint8_t id, uint8_t column)
{
    if (id >= CARDS || column >= COLUMNS)
        return false;
    uint8_t pos = s->position[id];
    if (pos == FACE_UP + column)
        return false;
    if (pos == FOUNDATION) {
        if (gopc_card_rank(id) != GOPC_RANK_K && s->position[id + GOPC_SUIT_COUNT] == FOUNDATION)
            return false;
    } else if (!is_face_up(pos) && !is_waste_top(s, id)) {
        return false;
    }

    uint8_t tip = card_at(s, FACE_UP + column);
    if (tip == GOPC_CARD_INVALID)
        return gopc_card_rank(id) == GOPC_RANK_K;
    return gopc_card_rank(tip) == gopc_card_rank(id) + 1 &&
           gopc_card_color(tip) != gopc_card_color(id);
}

gopc_state klondike_do_move_to_tableau(const gopc_state *s, uint8_t id, uint8_t column)
{
    gopc_state next = *s;
    uint8_t source = s->position[id];
    next.position[id] = FACE_UP + column;
    if (is_face_up(source)) {
        for (uint8_t lower = 0; lower < id; ++lower)
            if (s->position[lower] == source)
                next.position[lower] = FACE_UP + column;
        reveal_exposed(&next, source);
    }
    return next;
}

bool klondike_is_won(const gopc_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->position[id] != FOUNDATION)
            return false;
    return true;
}

static bool has_transfer(const gopc_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id) {
        if (klondike_can_move_to_foundation(s, id))
            return true;
        for (uint8_t col = 0; col < COLUMNS; ++col)
            if (klondike_can_move_to_tableau(s, id, col))
                return true;
    }
    return false;
}

bool klondike_is_lost(const gopc_state *s)
{
    if (klondike_is_won(s))
        return false;
    gopc_state current = *s;
    bool redealt = false;
    while (!has_transfer(&current)) {
        if (klondike_can_draw(&current)) {
            current = klondike_do_draw(&current);
        } else if (!redealt && klondike_can_redeal(&current)) {
            current = klondike_do_redeal(&current);
            /* With no transfers, a second redeal would repeat this exact state. */
            redealt = true;
        } else {
            return true;
        }
    }
    return false;
}
