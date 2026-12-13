#include "gopc/yukon.h"
#include "gopc/card.h"
#include <string.h>

enum {
    CARDS = 52, COLUMNS = 7, BOTTOM = 0x40, FOUNDATION = 0x50,
    FACE_DOWN = 0x80, LINK_MASK = 0x7F
};

bool yukon_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_YUKON_STANDARD)
        return false;
    gopc_state result;
    memset(result.position, GOPC_POSITION_OUTSIDE, sizeof result.position);
    result.rule = rule;
    size_t i = 0;
    for (uint8_t col = 0; col < COLUMNS; ++col) {
        uint8_t link = BOTTOM + col;
        uint8_t height = col == 0 ? 1 : col + 5;
        for (uint8_t d = 0; d < height; ++d) {
            uint8_t id = deck[i++];
            if (id >= CARDS || result.position[id] != GOPC_POSITION_OUTSIDE)
                return false;
            result.position[id] = link | (d < col ? FACE_DOWN : 0);
            link = id;
        }
    }
    *out_state = result;
    return true;
}

static uint8_t child(const gopc_state *s, uint8_t link)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if ((s->position[id] & LINK_MASK) == link)
            return id;
    return GOPC_CARD_INVALID;
}

static uint8_t column_of(const gopc_state *s, uint8_t id, uint8_t *out_index)
{
    uint8_t link = s->position[id] & LINK_MASK;
    uint8_t index = 0;
    while (link < CARDS) {
        link = s->position[link] & LINK_MASK;
        ++index;
    }
    if (out_index)
        *out_index = index;
    return link - BOTTOM;
}

bool yukon_get_position(const gopc_state *s, uint8_t id, yukon_position *out)
{
    if (!s || !out || id >= CARDS || s->position[id] == GOPC_POSITION_OUTSIDE)
        return false;
    if (s->position[id] == FOUNDATION) {
        *out = (yukon_position){.kind = GOPC_YUKON_FOUNDATION, .suit = gopc_card_suit(id),
                                .index = gopc_card_rank(id) - GOPC_RANK_A};
    } else {
        uint8_t index;
        uint8_t column = column_of(s, id, &index);
        *out = (yukon_position){.kind = GOPC_YUKON_TABLEAU, .column = column, .index = index,
                                .face_up = !(s->position[id] & FACE_DOWN)};
    }
    return true;
}

/* Either the top card ID or the empty column's bottom marker. */
static uint8_t destination_link(const gopc_state *s, uint8_t column)
{
    uint8_t link = BOTTOM + column;
    for (uint8_t id; (id = child(s, link)) != GOPC_CARD_INVALID;)
        link = id;
    return link;
}

uint8_t yukon_tableau_count(const gopc_state *s, uint8_t column)
{
    uint8_t n = 0;
    if (column < COLUMNS)
        for (uint8_t id = child(s, BOTTOM + column); id != GOPC_CARD_INVALID; id = child(s, id))
            ++n;
    return n;
}

bool yukon_tableau_card_at(const gopc_state *s, uint8_t column, uint8_t index,
                           uint8_t *out_id, bool *out_face_up)
{
    if (column >= COLUMNS || !out_id || !out_face_up)
        return false;
    uint8_t id = child(s, BOTTOM + column);
    while (id != GOPC_CARD_INVALID && index > 0) {
        id = child(s, id);
        --index;
    }
    if (id == GOPC_CARD_INVALID)
        return false;
    *out_id = id;
    *out_face_up = !(s->position[id] & FACE_DOWN);
    return true;
}

bool yukon_foundation_top(const gopc_state *s, uint8_t suit, uint8_t *out_id)
{
    if (suit >= GOPC_SUIT_COUNT || !out_id)
        return false;
    for (int id = GOPC_CARD_SPADE_K + suit; id >= 0; id -= GOPC_SUIT_COUNT)
        if (s->position[id] == FOUNDATION) {
            *out_id = (uint8_t)id;
            return true;
        }
    return false;
}

bool yukon_can_open(const gopc_state *s, uint8_t id)
{
    return id < CARDS && (s->position[id] & FACE_DOWN) && child(s, id) == GOPC_CARD_INVALID;
}

gopc_state yukon_do_open(const gopc_state *s, uint8_t id)
{
    gopc_state next = *s;
    next.position[id] &= LINK_MASK;
    return next;
}

bool yukon_can_move_to_foundation(const gopc_state *s, uint8_t id)
{
    return id < CARDS && s->position[id] < FOUNDATION && child(s, id) == GOPC_CARD_INVALID &&
           (gopc_card_rank(id) == GOPC_RANK_A || s->position[id - GOPC_SUIT_COUNT] == FOUNDATION);
}

bool yukon_is_safe_to_move_to_foundation(const gopc_state *s, uint8_t id)
{
    if (!yukon_can_move_to_foundation(s, id))
        return false;
    if (gopc_card_rank(id) == GOPC_RANK_A)
        return true;
    uint8_t lower = id - gopc_card_suit(id) - GOPC_SUIT_COUNT;
    for (uint8_t suit = 0; suit < GOPC_SUIT_COUNT; ++suit)
        if (s->position[lower + suit] != FOUNDATION)
            return false;
    return true;
}

gopc_state yukon_do_move_to_foundation(const gopc_state *s, uint8_t id)
{
    gopc_state next = *s;
    next.position[id] = FOUNDATION;
    return next;
}

static bool fits(const gopc_state *s, uint8_t id, uint8_t link)
{
    if (link >= BOTTOM)
        return gopc_card_rank(id) == GOPC_RANK_K;
    return !(s->position[link] & FACE_DOWN) &&
           gopc_card_color(id) != gopc_card_color(link) &&
           gopc_card_rank(id) + 1 == gopc_card_rank(link);
}

bool yukon_can_move_to_tableau(const gopc_state *s, uint8_t id, uint8_t dest)
{
    return id < CARDS && dest < COLUMNS && s->position[id] < FOUNDATION &&
           column_of(s, id, NULL) != dest && fits(s, id, destination_link(s, dest));
}

gopc_state yukon_do_move_to_tableau(const gopc_state *s, uint8_t id, uint8_t dest)
{
    gopc_state next = *s;
    next.position[id] = destination_link(s, dest);
    return next;
}

bool yukon_is_won(const gopc_state *s)
{
    for (uint8_t id = 0; id < CARDS; ++id)
        if (s->position[id] != FOUNDATION)
            return false;
    return true;
}

bool yukon_is_lost(const gopc_state *s)
{
    if (yukon_is_won(s))
        return false;
    uint8_t links[COLUMNS];
    for (uint8_t col = 0; col < COLUMNS; ++col) {
        links[col] = destination_link(s, col);
        if (yukon_can_open(s, links[col]) || yukon_can_move_to_foundation(s, links[col]))
            return false;
    }
    for (uint8_t id = 0; id < CARDS; ++id) {
        if (s->position[id] >= FOUNDATION)
            continue;
        uint8_t src = column_of(s, id, NULL);
        for (uint8_t dest = 0; dest < COLUMNS; ++dest)
            if (src != dest && fits(s, id, links[dest]))
                return false;
    }
    return true;
}
