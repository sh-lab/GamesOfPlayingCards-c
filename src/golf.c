#include "gopc/golf.h"
#include "gopc/card.h"
#include <string.h>

enum {
    COLUMNS = 7, HEIGHT = 5, TABLEAU_SIZE = COLUMNS * HEIGHT,
    STOCK = 0x30, HAND = 0x50, CARDS = 54
};

static uint8_t card_at(const golf_state *s, uint8_t pos)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] == pos)
            return id;
    return GOPC_CARD_INVALID;
}

static uint8_t count_range(const golf_state *s, uint8_t start, uint8_t end)
{
    uint8_t n = 0;
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->base.position[id] >= start && s->base.position[id] < end)
            ++n;
    return n;
}

bool golf_deal(const uint8_t *deck, size_t count, uint8_t rule, golf_state *out_state)
{
    if (!deck || !out_state || count < 52 || count > CARDS ||
        (rule != GOPC_RULE_GOLF_NO_LOOP && rule != GOPC_RULE_GOLF_LOOP))
        return false;
    golf_state s;
    memset(s.base.position, GOPC_POSITION_OUTSIDE, sizeof s.base.position);
    s.base.rule = rule;
    for (uint8_t i = 0; i < count; ++i) {
        uint8_t id = deck[i];
        if (id >= count || s.base.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        if (!i)
            s.base.position[id] = HAND;
        else if (i <= TABLEAU_SIZE)
            s.base.position[id] = i - 1;
        else
            s.base.position[id] = STOCK + i - TABLEAU_SIZE - 1;
    }
    *out_state = s;
    return true;
}

bool golf_get_position(const golf_state *s, uint8_t id, golf_position *out)
{
    if (!s || !out || id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos < TABLEAU_SIZE)
        *out = (golf_position){.kind = GOPC_GOLF_TABLEAU, .column = pos / HEIGHT, .index = pos % HEIGHT};
    else if (pos >= STOCK && pos < HAND)
        *out = (golf_position){.kind = GOPC_GOLF_STOCK, .index = pos - STOCK};
    else if (pos >= HAND && pos < HAND + CARDS)
        *out = (golf_position){.kind = GOPC_GOLF_HAND, .index = pos - HAND};
    else
        return false;
    return true;
}

uint8_t golf_stock_count(const golf_state *s)
{
    return count_range(s, STOCK, HAND);
}

bool golf_hand_top(const golf_state *s, uint8_t *out_id)
{
    uint8_t n = count_range(s, HAND, HAND + CARDS);
    if (!out_id || !n)
        return false;
    *out_id = card_at(s, HAND + n - 1);
    return true;
}

uint8_t golf_tableau_count(const golf_state *s, uint8_t column)
{
    return column < COLUMNS ? count_range(s, column * HEIGHT, (column + 1) * HEIGHT) : 0;
}

bool golf_tableau_card_at(const golf_state *s, uint8_t column, uint8_t index, uint8_t *out_id)
{
    if (!out_id || column >= COLUMNS || index >= HEIGHT)
        return false;
    uint8_t id = card_at(s, column * HEIGHT + index);
    if (id == GOPC_CARD_INVALID)
        return false;
    *out_id = id;
    return true;
}

bool golf_can_draw(const golf_state *s)
{
    return card_at(s, STOCK) != GOPC_CARD_INVALID;
}

static golf_state add_to_hand(const golf_state *s, uint8_t id)
{
    golf_state next = *s;
    next.base.position[id] = HAND + count_range(s, HAND, HAND + CARDS);
    return next;
}

golf_state golf_do_draw(const golf_state *s)
{
    return add_to_hand(s, card_at(s, STOCK + golf_stock_count(s) - 1));
}

bool golf_can_move_to_hand(const golf_state *s, uint8_t id)
{
    if (id >= CARDS || s->base.position[id] >= TABLEAU_SIZE)
        return false;
    uint8_t pos = s->base.position[id], top;
    if (pos % HEIGHT != HEIGHT - 1 && card_at(s, pos + 1) != GOPC_CARD_INVALID)
        return false;
    if (!golf_hand_top(s, &top))
        return false;
    if (id >= GOPC_CARD_JOKER || top >= GOPC_CARD_JOKER)
        return true;
    int diff = gopc_card_rank(id) - gopc_card_rank(top);
    return diff == 1 || diff == -1 ||
           (s->base.rule == GOPC_RULE_GOLF_LOOP && (diff == 12 || diff == -12));
}

golf_state golf_do_move_to_hand(const golf_state *s, uint8_t id)
{
    return add_to_hand(s, id);
}

bool golf_is_won(const golf_state *s)
{
    return count_range(s, 0, TABLEAU_SIZE) == 0;
}

bool golf_is_lost(const golf_state *s)
{
    if (golf_can_draw(s) || golf_is_won(s))
        return false;
    for (uint8_t id = 0; id < CARDS; ++id)
        if (golf_can_move_to_hand(s, id))
            return false;
    return true;
}
