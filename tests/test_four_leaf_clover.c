#include "check.h"
#include "gopc/card.h"
#include "gopc/four_leaf_clover.h"
#include <string.h>

int main(void)
{
    uint8_t deck[48], id, n = 0;
    for (uint8_t i = 0; i < 52; ++i)
        if (i < 36 || i >= 40)
            deck[n++] = i;
    gopc_state s;
    CHECK(four_leaf_clover_deal(deck, 48, GOPC_RULE_FOUR_LEAF_CLOVER_STANDARD, &s));
    CHECK(four_leaf_clover_field_card_at(&s, 15, &id) && id == 15);
    CHECK(!four_leaf_clover_field_card_at(&s, 16, &id) && id == 15);
    CHECK(four_leaf_clover_stock_count(&s) == 32 && four_leaf_clover_is_lost(&s));

    /* Swap the six and nine of clubs into slots 2 and 9. */
    deck[22] = 2;
    deck[2] = 22;
    deck[34] = 9;
    deck[9] = 34;
    CHECK(four_leaf_clover_deal(deck, 48, s.rule, &s));
    const uint8_t pair[] = {34, 22};
    CHECK(four_leaf_clover_can_remove(&s, pair, 2) && !four_leaf_clover_is_lost(&s));
    CHECK(!four_leaf_clover_can_remove(&s, (uint8_t[]){34, 34}, 2));
    gopc_state mixed = s;
    mixed.position[20] = 2;
    mixed.position[22] = s.position[20];
    CHECK(!four_leaf_clover_can_remove(&mixed, (uint8_t[]){20, 34}, 2));
    CHECK(!four_leaf_clover_can_remove(&s, (uint8_t[]){GOPC_CARD_INVALID, 22}, 2));
    CHECK(!four_leaf_clover_can_remove(&s, NULL, 2) && !four_leaf_clover_can_remove(&s, pair, 6));
    gopc_state next = four_leaf_clover_do_remove(&s, pair, 2);
    four_leaf_clover_position pos;
    for (uint8_t i = 0; i < 2; ++i) {
        CHECK(four_leaf_clover_get_position(&s, 16 + i, &pos) &&
              pos.kind == GOPC_FOUR_LEAF_CLOVER_STOCK && pos.index == i);
        CHECK(four_leaf_clover_get_position(&next, 16 + i, &pos) &&
              pos.kind == GOPC_FOUR_LEAF_CLOVER_FIELD && pos.index == 0);
        CHECK(four_leaf_clover_field_card_at(&next, pos.slot, &id) && id == 16 + i);
        CHECK(four_leaf_clover_get_position(&next, pair[i], &pos) &&
              pos.kind == GOPC_FOUR_LEAF_CLOVER_REMOVED && !pos.slot && !pos.index);
    }
    CHECK(four_leaf_clover_get_position(&next, 18, &pos) &&
          pos.kind == GOPC_FOUR_LEAF_CLOVER_STOCK && pos.index == 0);
    CHECK(!four_leaf_clover_get_position(&next, 36, &pos) && !four_leaf_clover_get_position(&next, 53, &pos));
    CHECK(!four_leaf_clover_get_position(&next, 54, &pos) && !four_leaf_clover_get_position(NULL, 0, &pos));
    CHECK(!four_leaf_clover_get_position(&next, 0, NULL) && pos.kind == GOPC_FOUR_LEAF_CLOVER_STOCK);
    CHECK(next.position[16] == 2 && next.position[17] == 9 && next.position[18] == 0x20);
    CHECK(s.position[22] == 2 && four_leaf_clover_stock_count(&next) == 30);

    /* Deal each suit in four removable groups: A-5, 6+9, 7+8, J/Q/K. */
    const uint8_t ranks[] = {1, 2, 3, 4, 5, 6, 9, 7, 8, 11, 12, 13};
    const uint8_t sizes[] = {5, 2, 2, 3};
    for (uint8_t suit = 0; suit < 4; ++suit)
        for (uint8_t i = 0; i < 12; ++i)
            deck[12 * suit + i] = 4 * (ranks[i] - 1) + suit;
    CHECK(four_leaf_clover_deal(deck, 48, s.rule, &next));
    CHECK(!four_leaf_clover_can_remove(&next, (uint8_t[]){40, 12}, 2));
    for (uint8_t group = 0, start = 0; start < 48; ++group) {
        uint8_t count = sizes[group % 4];
        CHECK(four_leaf_clover_can_remove(&next, deck + start, count));
        CHECK(!four_leaf_clover_is_lost(&next));
        gopc_state after = four_leaf_clover_do_remove(&next, deck + start, count);
        if (start == 31) {
            CHECK(four_leaf_clover_stock_count(&next) == 1);
            for (uint8_t slot = 0; slot < 16; ++slot)
                CHECK(four_leaf_clover_field_card_at(&next, slot, &id));
            uint8_t a = next.position[deck[start]], b = next.position[deck[start + 1]];
            CHECK(four_leaf_clover_stock_count(&after) == 0);
            CHECK(four_leaf_clover_field_card_at(&after, a < b ? a : b, &id) && id == deck[47]);
            CHECK(!four_leaf_clover_field_card_at(&after, a < b ? b : a, &id));
        }
        start += count;
        next = after;
    }
    CHECK(four_leaf_clover_is_won(&next) && !four_leaf_clover_is_lost(&next));

    next = s;
    deck[47] = 36;
    CHECK(!four_leaf_clover_deal(deck, 48, s.rule, &s));
    deck[47] = deck[0];
    CHECK(!four_leaf_clover_deal(deck, 48, s.rule, &s));
    CHECK(memcmp(&s, &next, sizeof s) == 0);
    return 0;
}
