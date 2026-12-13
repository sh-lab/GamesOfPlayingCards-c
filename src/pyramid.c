#include "gopc/pyramid.h"
#include "gopc/card.h"
#include <string.h>

enum {
    FIELD = 28, STOCK = 0x20, DISCARD = 0x40, HAND = 0x60, JOKER = 0x70,
    REMOVED = 0x80, CARDS = 54
};

static bool read_card(const pyramid_state *s, uint8_t pos, uint8_t *out)
{
    if (out)
        for (uint8_t id = 0; id < CARDS; ++id)
            if (s->base.position[id] == pos) {
                *out = id;
                return true;
            }
    return false;
}

bool pyramid_deal(const uint8_t *deck, size_t count, uint8_t rule, pyramid_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_PYRAMID_STANDARD)
        return false;
    pyramid_state s;
    memset(s.base.position, GOPC_POSITION_OUTSIDE, sizeof s.base.position);
    s.base.rule = rule;
    uint8_t n = 0;
    for (size_t i = 0; i < count; ++i) {
        uint8_t id = deck[i];
        if (id >= CARDS || s.base.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        if (id >= GOPC_CARD_JOKER)
            s.base.position[id] = JOKER + id - GOPC_CARD_JOKER;
        else {
            s.base.position[id] = n < FIELD ? n : STOCK + n - FIELD;
            ++n;
        }
    }
    *out_state = s;
    return true;
}

static uint8_t pile_count(const pyramid_state *s, uint8_t base)
{
    uint8_t count = 0;
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
        if (s->base.position[id] >= base && s->base.position[id] < base + 24)
            ++count;
    return count;
}

uint8_t pyramid_stock_count(const pyramid_state *s)
{
    return pile_count(s, STOCK);
}

static uint8_t field_row(uint8_t pos)
{
    uint8_t row = 0;
    while ((row + 1) * (row + 2) / 2 <= pos)
        ++row;
    return row;
}

bool pyramid_get_position(const pyramid_state *s, uint8_t id, pyramid_position *out)
{
    if (!s || !out || id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id];
    if (pos < FIELD) {
        uint8_t row = field_row(pos);
        *out = (pyramid_position){.kind = GOPC_PYRAMID_FIELD, .row = row,
                                  .column = pos - row * (row + 1) / 2};
    } else if (pos >= STOCK && pos < STOCK + 24)
        *out = (pyramid_position){.kind = GOPC_PYRAMID_STOCK, .index = pos - STOCK};
    else if (pos >= DISCARD && pos < DISCARD + 24)
        *out = (pyramid_position){.kind = GOPC_PYRAMID_DISCARD, .index = pos - DISCARD};
    else if (pos == HAND)
        *out = (pyramid_position){.kind = GOPC_PYRAMID_HAND};
    else if (pos == JOKER || pos == JOKER + 1)
        *out = (pyramid_position){.kind = GOPC_PYRAMID_JOKER, .slot = pos - JOKER};
    else if (pos == REMOVED)
        *out = (pyramid_position){.kind = GOPC_PYRAMID_REMOVED};
    else
        return false;
    return true;
}

bool pyramid_field_card_at(const pyramid_state *s, uint8_t row, uint8_t column, uint8_t *out)
{
    return row < 7 && column <= row && read_card(s, row * (row + 1) / 2 + column, out);
}

bool pyramid_joker_at(const pyramid_state *s, uint8_t slot, uint8_t *out)
{
    return slot < 2 && read_card(s, JOKER + slot, out);
}

bool pyramid_hand_card(const pyramid_state *s, uint8_t *out)
{
    return read_card(s, HAND, out);
}

bool pyramid_discard_top(const pyramid_state *s, uint8_t *out)
{
    uint8_t n = pile_count(s, DISCARD);
    return n && read_card(s, DISCARD + n - 1, out);
}

bool pyramid_can_select_for_remove(const pyramid_state *s, uint8_t id)
{
    if (id >= CARDS)
        return false;
    uint8_t pos = s->base.position[id], other;
    if (pos == HAND || pos == JOKER || pos == JOKER + 1)
        return true;
    if (pos >= DISCARD && pos < DISCARD + 24)
        return !read_card(s, pos + 1, &other);
    if (pos >= FIELD)
        return false;
    if (pos >= 21)
        return true;
    uint8_t row = field_row(pos);
    return !read_card(s, pos + row + 1, &other) && !read_card(s, pos + row + 2, &other);
}

bool pyramid_can_remove_king(const pyramid_state *s, uint8_t id)
{
    return id < GOPC_CARD_JOKER && gopc_card_rank(id) == GOPC_RANK_K &&
           pyramid_can_select_for_remove(s, id);
}

pyramid_state pyramid_do_remove_king(const pyramid_state *s, uint8_t id)
{
    pyramid_state next = *s;
    next.base.position[id] = REMOVED;
    return next;
}

bool pyramid_can_remove_pair(const pyramid_state *s, uint8_t a, uint8_t b)
{
    return a != b && pyramid_can_select_for_remove(s, a) && pyramid_can_select_for_remove(s, b) &&
           (a >= GOPC_CARD_JOKER || b >= GOPC_CARD_JOKER || gopc_card_rank(a) + gopc_card_rank(b) == 13);
}

pyramid_state pyramid_do_remove_pair(const pyramid_state *s, uint8_t a, uint8_t b)
{
    pyramid_state next = *s;
    next.base.position[a] = next.base.position[b] = REMOVED;
    return next;
}

bool pyramid_can_draw(const pyramid_state *s)
{
    return pyramid_stock_count(s) != 0;
}

pyramid_state pyramid_do_draw(const pyramid_state *s)
{
    pyramid_state next = *s;
    uint8_t id;
    if (pyramid_hand_card(s, &id))
        next.base.position[id] = DISCARD + pile_count(s, DISCARD);
    if (read_card(s, STOCK + pyramid_stock_count(s) - 1, &id))
        next.base.position[id] = HAND;
    return next;
}

bool pyramid_can_redeal(const pyramid_state *s)
{
    return !pyramid_can_draw(s) && pile_count(s, DISCARD) != 0;
}

pyramid_state pyramid_do_redeal(const pyramid_state *s)
{
    pyramid_state next = *s;
    uint8_t count = pile_count(s, DISCARD);
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id) {
        uint8_t pos = s->base.position[id];
        if (pos >= DISCARD && pos < DISCARD + count)
            next.base.position[id] = STOCK + count - 1 - (pos - DISCARD);
    }
    return next;
}

bool pyramid_is_won(const pyramid_state *s)
{
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
        if (s->base.position[id] < FIELD)
            return false;
    return true;
}

static bool has_removal(const pyramid_state *s)
{
    unsigned ranks = 0;
    bool joker = false;
    for (uint8_t id = 0; id < CARDS; ++id) {
        if (!pyramid_can_select_for_remove(s, id))
            continue;
        if (id >= GOPC_CARD_JOKER) {
            if (ranks || joker)
                return true;
            joker = true;
        } else {
            uint8_t rank = gopc_card_rank(id);
            if (rank == GOPC_RANK_K || (ranks & (1u << (13 - rank))))
                return true;
            ranks |= 1u << rank;
        }
    }
    return false;
}

bool pyramid_is_lost(const pyramid_state *s)
{
    if (pyramid_is_won(s))
        return false;
    pyramid_state current = *s, checkpoint;
    bool seen_redeal = false;
    for (;;) {
        if (has_removal(&current))
            return false;
        if (pyramid_can_draw(&current))
            current = pyramid_do_draw(&current);
        else if (pyramid_can_redeal(&current)) {
            current = pyramid_do_redeal(&current);
            /* Between redeals, the surviving hand/stock order rotates deterministically. */
            uint8_t hand;
            if (!pyramid_hand_card(&current, &hand))
                continue;
            if (!seen_redeal) {
                checkpoint = current;
                seen_redeal = true;
            } else if (memcmp(&checkpoint, &current, sizeof current) == 0)
                return true;
        } else
            return true;
    }
}
