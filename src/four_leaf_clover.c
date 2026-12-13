#include "gopc/four_leaf_clover.h"
#include "gopc/card.h"
#include <string.h>

enum { CARDS = 48, SLOTS = 16, STOCK = 0x20, REMOVED = 0x50 };

bool four_leaf_clover_deal(const uint8_t *deck, size_t count, uint8_t rule, gopc_state *out_state)
{
    if (!deck || !out_state || count != CARDS || rule != GOPC_RULE_FOUR_LEAF_CLOVER_STANDARD)
        return false;
    gopc_state s;
    memset(s.position, GOPC_POSITION_OUTSIDE, sizeof s.position);
    s.rule = rule;
    for (size_t i = 0; i < count; ++i) {
        uint8_t id = deck[i];
        if (id >= GOPC_CARD_JOKER || gopc_card_rank(id) == GOPC_RANK_10 ||
            s.position[id] != GOPC_POSITION_OUTSIDE)
            return false;
        s.position[id] = i < SLOTS ? i : STOCK + i - SLOTS;
    }
    *out_state = s;
    return true;
}

bool four_leaf_clover_get_position(const gopc_state *s, uint8_t id, four_leaf_clover_position *out)
{
    if (!s || !out || id >= sizeof s->position)
        return false;
    uint8_t pos = s->position[id];
    if (pos < SLOTS)
        *out = (four_leaf_clover_position){.kind = GOPC_FOUR_LEAF_CLOVER_FIELD, .slot = pos};
    else if (pos >= STOCK && pos < STOCK + CARDS - SLOTS)
        *out = (four_leaf_clover_position){.kind = GOPC_FOUR_LEAF_CLOVER_STOCK, .index = pos - STOCK};
    else if (pos == REMOVED)
        *out = (four_leaf_clover_position){.kind = GOPC_FOUR_LEAF_CLOVER_REMOVED};
    else
        return false;
    return true;
}

bool four_leaf_clover_field_card_at(const gopc_state *s, uint8_t slot, uint8_t *out)
{
    if (slot < SLOTS && out)
        for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
            if (s->position[id] == slot) {
                *out = id;
                return true;
            }
    return false;
}

uint8_t four_leaf_clover_stock_count(const gopc_state *s)
{
    uint8_t n = 0;
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
        if (s->position[id] >= STOCK && s->position[id] < STOCK + CARDS - SLOTS)
            ++n;
    return n;
}

bool four_leaf_clover_can_remove(const gopc_state *s, const uint8_t *ids, size_t count)
{
    if (!ids || count < 2 || count > 5)
        return false;
    unsigned ranks = 0, sum = 0;
    for (size_t i = 0; i < count; ++i) {
        uint8_t id = ids[i];
        if (id >= GOPC_CARD_JOKER || s->position[id] >= SLOTS ||
            gopc_card_suit(id) != gopc_card_suit(ids[0]))
            return false;
        uint8_t rank = gopc_card_rank(id);
        if (ranks & (1u << rank))
            return false;
        ranks |= 1u << rank;
        sum += rank;
    }
    return (sum == 15 && ranks < (1u << GOPC_RANK_10)) ||
           ranks == ((1u << GOPC_RANK_J) | (1u << GOPC_RANK_Q) | (1u << GOPC_RANK_K));
}

gopc_state four_leaf_clover_do_remove(const gopc_state *s, const uint8_t *ids, size_t count)
{
    gopc_state next = *s;
    unsigned slots = 0;
    for (size_t i = 0; i < count; ++i) {
        slots |= 1u << s->position[ids[i]];
        next.position[ids[i]] = REMOVED;
    }
    uint8_t filled = 0;
    for (uint8_t slot = 0; slot < SLOTS; ++slot) {
        if (!(slots & (1u << slot)))
            continue;
        for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
            if (next.position[id] == STOCK + filled) {
                next.position[id] = slot;
                ++filled;
                break;
            }
    }
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
        if (next.position[id] >= STOCK && next.position[id] < REMOVED)
            next.position[id] -= filled;
    return next;
}

bool four_leaf_clover_is_won(const gopc_state *s)
{
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
        if (s->position[id] < REMOVED)
            return false;
    return true;
}

bool four_leaf_clover_is_lost(const gopc_state *s)
{
    if (four_leaf_clover_is_won(s))
        return false;
    for (uint8_t suit = 0; suit < GOPC_SUIT_COUNT; ++suit) {
        /* Bit n is set when some subset of this suit's number cards sums to n. */
        uint32_t sums = 1;
        unsigned faces = 0;
        for (uint8_t id = suit; id < GOPC_CARD_JOKER; id += GOPC_SUIT_COUNT) {
            if (s->position[id] >= SLOTS)
                continue;
            uint8_t rank = gopc_card_rank(id);
            if (rank < GOPC_RANK_10)
                sums |= sums << rank;
            else
                ++faces;
        }
        if (faces == 3 || (sums & (1u << 15)))
            return false;
    }
    return true;
}
