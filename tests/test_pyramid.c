#include "check.h"
#include "gopc/card.h"
#include "gopc/pyramid.h"
#include "gopc/pyramid_moves.h"
#include <string.h>

static void check_moves(const pyramid_state *s)
{
    pyramid_state before = *s;
    pyramid_move expected[128], actual[128];
    size_t n = 0;
    if (pyramid_can_draw(s))
        expected[n++] = (pyramid_move){GOPC_PYRAMID_MOVE_DRAW, GOPC_CARD_INVALID, GOPC_CARD_INVALID};
    if (pyramid_can_redeal(s))
        expected[n++] = (pyramid_move){GOPC_PYRAMID_MOVE_REDEAL, GOPC_CARD_INVALID, GOPC_CARD_INVALID};
    for (uint8_t a = 0; a < 54; ++a)
        if (pyramid_can_remove_king(s, a))
            expected[n++] = (pyramid_move){GOPC_PYRAMID_MOVE_REMOVE_KING, a, GOPC_CARD_INVALID};
    for (uint8_t a = 0; a < 54; ++a)
        for (uint8_t b = a + 1; b < 54; ++b)
            if (pyramid_can_remove_pair(s, a, b))
                expected[n++] = (pyramid_move){GOPC_PYRAMID_MOVE_REMOVE_PAIR, a, b};

    CHECK(pyramid_get_legal_moves(s, NULL, 0) == n);
    CHECK(pyramid_get_legal_moves(s, NULL, n + 1) == n);
    CHECK(n + 1 < sizeof actual / sizeof *actual);
    const size_t capacities[] = {0, n / 2, n, n + 1};
    for (size_t c = 0; c < sizeof capacities / sizeof *capacities; ++c) {
        size_t cap = capacities[c], written = cap < n ? cap : n;
        memset(actual, 0xAB, sizeof actual);
        CHECK(pyramid_get_legal_moves(s, actual, cap) == n);
        CHECK(actual[written].first_id == 0xAB);
        for (size_t i = 0; i < written; ++i) {
            CHECK(actual[i].kind == expected[i].kind && actual[i].first_id == expected[i].first_id &&
                  actual[i].second_id == expected[i].second_id);
            if (c != 3)
                continue;
            pyramid_state direct = *s;
            switch (expected[i].kind) {
            case GOPC_PYRAMID_MOVE_DRAW: direct = pyramid_do_draw(s); break;
            case GOPC_PYRAMID_MOVE_REDEAL: direct = pyramid_do_redeal(s); break;
            case GOPC_PYRAMID_MOVE_REMOVE_KING: direct = pyramid_do_remove_king(s, expected[i].first_id); break;
            case GOPC_PYRAMID_MOVE_REMOVE_PAIR:
                direct = pyramid_do_remove_pair(s, expected[i].first_id, expected[i].second_id); break;
            }
            pyramid_state after = pyramid_do_move(s, actual[i]);
            CHECK(memcmp(&after, &direct, sizeof after) == 0);
        }
    }
    CHECK(memcmp(s, &before, sizeof before) == 0);
}

static void check_redeal_cycle(void)
{
    /* All high field cards are covered by low cards. Draw and remove
       the three remaining queens with aces without disturbing the field. */
    const uint8_t deck[] = {
        24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
        4, 5, 6, 7, 8, 9, 10,
        51, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 3, 48, 49, 50, 0, 45, 1, 46, 2, 47,
        52, 53
    };
    pyramid_state s;
    CHECK(pyramid_deal(deck, sizeof deck, GOPC_RULE_PYRAMID_STANDARD, &s));
    CHECK(pyramid_can_remove_pair(&s, 52, 53));
    s = pyramid_do_remove_pair(&s, 52, 53);
    for (int ace = 2; ace >= 0; --ace) {
        CHECK(pyramid_can_draw(&s));
        s = pyramid_do_draw(&s);
        CHECK(pyramid_can_draw(&s));
        s = pyramid_do_draw(&s);
        CHECK(pyramid_can_remove_pair(&s, ace, 45 + ace));
        s = pyramid_do_remove_pair(&s, ace, 45 + ace);
    }
    for (int king = 50; king >= 48; --king) {
        CHECK(pyramid_can_draw(&s));
        s = pyramid_do_draw(&s);
        CHECK(pyramid_can_remove_king(&s, king));
        if (king != 48)
            s = pyramid_do_remove_king(&s, king);
    }
    for (int keep_king = 0; keep_king <= 1; ++keep_king) {
        pyramid_state end = keep_king ? s : pyramid_do_remove_king(&s, 48);
        while (pyramid_can_draw(&end))
            end = pyramid_do_draw(&end);
        CHECK(pyramid_can_remove_king(&end, 51));
        end = pyramid_do_remove_king(&end, 51);
        CHECK(pyramid_can_redeal(&end));
        CHECK(!pyramid_is_won(&end));
        CHECK(pyramid_is_lost(&end) == !keep_king);
        check_moves(&end);
        if (keep_king) {
            CHECK(!pyramid_can_remove_king(&end, 48));
            end = pyramid_do_redeal(&end);
            CHECK(pyramid_can_draw(&end));
            end = pyramid_do_draw(&end);
            CHECK(pyramid_can_remove_king(&end, 48));
        }
    }
}

int main(void)
{
    uint8_t deck[54] = {53, 52}, id = GOPC_CARD_INVALID;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i + 2] = i;
    pyramid_state s;
    CHECK(pyramid_deal(deck, 54, GOPC_RULE_PYRAMID_STANDARD, &s));
    pyramid_position pos;
    for (uint8_t card = 0; card < 28; ++card) {
        CHECK(pyramid_get_position(&s, card, &pos) && pos.kind == GOPC_PYRAMID_FIELD);
        CHECK(pyramid_field_card_at(&s, pos.row, pos.column, &id) && id == card);
    }
    CHECK(pyramid_get_position(&s, 53, &pos) && pos.kind == GOPC_PYRAMID_JOKER && pos.slot == 1);
    CHECK(!pyramid_get_position(&s, 54, &pos) && !pyramid_get_position(NULL, 0, &pos));
    CHECK(!pyramid_get_position(&s, 0, NULL) && pos.kind == GOPC_PYRAMID_JOKER && pos.slot == 1);
    CHECK(pyramid_field_card_at(&s, 5, 0, &id) && id == 15);
    CHECK(pyramid_joker_at(&s, 0, &id) && id == 52);
    CHECK(!pyramid_field_card_at(&s, 7, 0, &id) && id == 52);
    CHECK(!pyramid_joker_at(&s, 2, &id) && !pyramid_joker_at(&s, 1, NULL));
    CHECK(!pyramid_can_remove_pair(&s, 52, 52) && !pyramid_can_select_for_remove(&s, GOPC_CARD_INVALID));
    CHECK(pyramid_can_remove_pair(&s, 21, 24) && !pyramid_can_remove_pair(&s, 21, 22));
    CHECK(!pyramid_can_remove_pair(&s, 52, 15) && pyramid_can_remove_pair(&s, 52, 21));
    pyramid_state next = pyramid_do_remove_pair(&s, 52, 21);
    CHECK(pyramid_get_position(&next, 52, &pos) && pos.kind == GOPC_PYRAMID_REMOVED);
    CHECK(pyramid_get_position(&next, 21, &pos) && pos.kind == GOPC_PYRAMID_REMOVED &&
          !pos.row && !pos.column && !pos.slot && !pos.index);
    CHECK(!pyramid_can_select_for_remove(&next, 15) && pyramid_can_select_for_remove(&s, 21));
    next = pyramid_do_remove_pair(&next, 53, 22);
    CHECK(pyramid_can_select_for_remove(&next, 15));

    next = pyramid_do_draw(&s);
    CHECK(pyramid_can_remove_king(&next, 51));
    next = pyramid_do_draw(&next);
    CHECK(pyramid_hand_card(&next, &id) && id == 50);
    check_moves(&next);
    CHECK(pyramid_get_position(&next, 50, &pos) && pos.kind == GOPC_PYRAMID_HAND);
    CHECK(pyramid_get_position(&next, 51, &pos) && pos.kind == GOPC_PYRAMID_DISCARD && pos.index == 0);
    CHECK(pyramid_discard_top(&next, &id) && id == 51);
    CHECK(pyramid_stock_count(&s) == 24 && pyramid_stock_count(&next) == 22);
    while (pyramid_can_draw(&next))
        next = pyramid_do_draw(&next);
    CHECK(!pyramid_can_select_for_remove(&next, 51) && pyramid_can_redeal(&next));
    next = pyramid_do_redeal(&next);
    CHECK(pyramid_get_position(&next, 51, &pos) && pos.kind == GOPC_PYRAMID_STOCK && pos.index == 22);
    CHECK(pyramid_hand_card(&next, &id) && id == 28);
    CHECK(!pyramid_discard_top(&next, &id) && pyramid_stock_count(&next) == 23);
    next = pyramid_do_draw(&next);
    CHECK(pyramid_hand_card(&next, &id) && id == 51);

    check_redeal_cycle();
    memset(next.base.position, 0x80, sizeof next.base.position);
    next.base.position[48] = 0;
    CHECK(pyramid_can_remove_king(&next, 48) && !pyramid_can_redeal(&next));
    next = pyramid_do_remove_king(&next, 48);
    CHECK(pyramid_is_won(&next) && !pyramid_is_lost(&next));
    check_moves(&next);
    next.base.position[49] = 0x20;
    CHECK(pyramid_can_draw(&next) && pyramid_is_won(&next) && !pyramid_is_lost(&next));
    check_moves(&next);

    next = s;
    deck[53] = deck[0];
    CHECK(!pyramid_deal(deck, 54, s.base.rule, &s));
    CHECK(!pyramid_deal(NULL, 54, s.base.rule, &s));
    CHECK(memcmp(&s, &next, sizeof s) == 0);
    return 0;
}
