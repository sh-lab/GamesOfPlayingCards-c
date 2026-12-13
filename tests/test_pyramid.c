#include "check.h"
#include "gopc/card.h"
#include "gopc/pyramid.h"
#include <string.h>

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
    gopc_state s;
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
        gopc_state end = keep_king ? s : pyramid_do_remove_king(&s, 48);
        while (pyramid_can_draw(&end))
            end = pyramid_do_draw(&end);
        CHECK(pyramid_can_remove_king(&end, 51));
        end = pyramid_do_remove_king(&end, 51);
        CHECK(pyramid_can_redeal(&end));
        CHECK(!pyramid_is_won(&end));
        CHECK(pyramid_is_lost(&end) == !keep_king);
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
    gopc_state s;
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
    gopc_state next = pyramid_do_remove_pair(&s, 52, 21);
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
    memset(next.position, 0x80, sizeof next.position);
    next.position[48] = 0;
    CHECK(pyramid_can_remove_king(&next, 48) && !pyramid_can_redeal(&next));
    next = pyramid_do_remove_king(&next, 48);
    CHECK(pyramid_is_won(&next) && !pyramid_is_lost(&next));
    next.position[49] = 0x20;
    CHECK(pyramid_can_draw(&next) && pyramid_is_won(&next) && !pyramid_is_lost(&next));

    next = s;
    deck[53] = deck[0];
    CHECK(!pyramid_deal(deck, 54, s.rule, &s));
    CHECK(!pyramid_deal(NULL, 54, s.rule, &s));
    CHECK(memcmp(&s, &next, sizeof s) == 0);
    return 0;
}
