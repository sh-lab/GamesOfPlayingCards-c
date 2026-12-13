#include "check.h"
#include "gopc/card.h"
#include "gopc/four_leaf_clover.h"
#include "gopc/four_leaf_clover_moves.h"
#include <string.h>

static void check_moves(void)
{
    uint8_t deck[48] = {46, 42, 48, 44, 40, 33, 21, 5, 1, 32, 20, 16, 12, 8, 4, 0};
    size_t filled = 16;
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id)
        if (gopc_card_rank(id) != GOPC_RANK_10 && !memchr(deck, id, 16))
            deck[filled++] = id;
    four_leaf_clover_state s;
    CHECK(four_leaf_clover_deal(deck, filled, GOPC_RULE_FOUR_LEAF_CLOVER_STANDARD, &s));
    const four_leaf_clover_state before = s;
    /* Each row holds the count followed by the sorted card IDs. */
    const uint8_t expected[][6] = {
        {2, 20, 32}, {2, 21, 33},
        {3, 0, 16, 32}, {3, 4, 12, 32}, {3, 12, 16, 20}, {3, 40, 44, 48},
        {4, 0, 4, 8, 32}, {4, 0, 8, 16, 20}, {4, 4, 8, 12, 20},
        {5, 0, 4, 8, 12, 16}
    };
    enum { N = sizeof expected / sizeof *expected };
    CHECK(four_leaf_clover_get_legal_moves(&s, NULL, 0) == N);
    CHECK(four_leaf_clover_get_legal_moves(&s, NULL, N) == N);
    for (size_t cap = 0; cap <= N + 1; ++cap) {
        four_leaf_clover_move moves[N + 1] = {0};
        CHECK(four_leaf_clover_get_legal_moves(&s, moves, cap) == N);
        size_t written = cap < N ? cap : N;
        CHECK(moves[written].count == 0);
        for (size_t i = 0; i < written; ++i) {
            uint8_t count = expected[i][0];
            CHECK(moves[i].kind == GOPC_FOUR_LEAF_CLOVER_MOVE_REMOVE && moves[i].count == count);
            CHECK(memcmp(moves[i].card_ids, expected[i] + 1, count) == 0);
            for (size_t j = count; j < 5; ++j)
                CHECK(moves[i].card_ids[j] == GOPC_CARD_INVALID);
            if (cap == N) {
                CHECK(four_leaf_clover_can_remove(&s, expected[i] + 1, count));
                four_leaf_clover_state direct = four_leaf_clover_do_remove(&s, expected[i] + 1, count);
                four_leaf_clover_state after = four_leaf_clover_do_move(&s, moves[i]);
                CHECK(memcmp(&after, &direct, sizeof after) == 0);
            }
        }
    }
    CHECK(memcmp(&before, &s, sizeof s) == 0);
}

int main(void)
{
    check_moves();
    uint8_t deck[48], id, n = 0;
    for (uint8_t i = 0; i < 52; ++i)
        if (i < 36 || i >= 40)
            deck[n++] = i;
    four_leaf_clover_state s;
    CHECK(four_leaf_clover_deal(deck, 48, GOPC_RULE_FOUR_LEAF_CLOVER_STANDARD, &s));
    CHECK(four_leaf_clover_field_card_at(&s, 15, &id) && id == 15);
    CHECK(!four_leaf_clover_field_card_at(&s, 16, &id) && id == 15);
    CHECK(four_leaf_clover_stock_count(&s) == 32 && four_leaf_clover_is_lost(&s));
    four_leaf_clover_move untouched = {.count = 7};
    CHECK(four_leaf_clover_get_legal_moves(&s, &untouched, 1) == 0 && untouched.count == 7);

    /* Swap the six and nine of clubs into slots 2 and 9. */
    deck[22] = 2;
    deck[2] = 22;
    deck[34] = 9;
    deck[9] = 34;
    CHECK(four_leaf_clover_deal(deck, 48, s.base.rule, &s));
    const uint8_t pair[] = {34, 22};
    CHECK(four_leaf_clover_can_remove(&s, pair, 2) && !four_leaf_clover_is_lost(&s));
    CHECK(!four_leaf_clover_can_remove(&s, (uint8_t[]){34, 34}, 2));
    four_leaf_clover_state mixed = s;
    mixed.base.position[20] = 2;
    mixed.base.position[22] = s.base.position[20];
    CHECK(!four_leaf_clover_can_remove(&mixed, (uint8_t[]){20, 34}, 2));
    CHECK(!four_leaf_clover_can_remove(&s, (uint8_t[]){GOPC_CARD_INVALID, 22}, 2));
    CHECK(!four_leaf_clover_can_remove(&s, NULL, 2) && !four_leaf_clover_can_remove(&s, pair, 6));
    four_leaf_clover_state next = four_leaf_clover_do_remove(&s, pair, 2);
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
    CHECK(next.base.position[16] == 2 && next.base.position[17] == 9 && next.base.position[18] == 0x20);
    CHECK(s.base.position[22] == 2 && four_leaf_clover_stock_count(&next) == 30);

    /* Deal each suit in four removable groups: A-5, 6+9, 7+8, J/Q/K. */
    const uint8_t ranks[] = {1, 2, 3, 4, 5, 6, 9, 7, 8, 11, 12, 13};
    const uint8_t sizes[] = {5, 2, 2, 3};
    for (uint8_t suit = 0; suit < 4; ++suit)
        for (uint8_t i = 0; i < 12; ++i)
            deck[12 * suit + i] = 4 * (ranks[i] - 1) + suit;
    CHECK(four_leaf_clover_deal(deck, 48, s.base.rule, &next));
    CHECK(!four_leaf_clover_can_remove(&next, (uint8_t[]){40, 12}, 2));
    for (uint8_t group = 0, start = 0; start < 48; ++group) {
        uint8_t count = sizes[group % 4];
        CHECK(four_leaf_clover_can_remove(&next, deck + start, count));
        CHECK(!four_leaf_clover_is_lost(&next));
        four_leaf_clover_state after = four_leaf_clover_do_remove(&next, deck + start, count);
        if (start == 31) {
            CHECK(four_leaf_clover_stock_count(&next) == 1);
            for (uint8_t slot = 0; slot < 16; ++slot)
                CHECK(four_leaf_clover_field_card_at(&next, slot, &id));
            uint8_t a = next.base.position[deck[start]], b = next.base.position[deck[start + 1]];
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
    CHECK(!four_leaf_clover_deal(deck, 48, s.base.rule, &s));
    deck[47] = deck[0];
    CHECK(!four_leaf_clover_deal(deck, 48, s.base.rule, &s));
    CHECK(memcmp(&s, &next, sizeof s) == 0);
    return 0;
}
