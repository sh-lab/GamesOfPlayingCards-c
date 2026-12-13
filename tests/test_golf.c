#include "check.h"
#include "gopc/golf.h"
#include <string.h>

static void check_deal(uint8_t *deck)
{
    gopc_state s;
    uint8_t id;
    golf_position pos;
    for (uint8_t size = 52; size <= 54; ++size) {
        CHECK(golf_deal(deck, size, GOPC_RULE_GOLF_NO_LOOP, &s));
        CHECK(golf_hand_top(&s, &id) && id == 0);
        for (uint8_t col = 0; col < 7; ++col) {
            CHECK(golf_tableau_count(&s, col) == 5);
            for (uint8_t i = 0; i < 5; ++i) {
                CHECK(golf_tableau_card_at(&s, col, i, &id) && id == 1 + 5 * col + i);
                CHECK(s.position[id] == 5 * col + i);
                CHECK(golf_get_position(&s, id, &pos) && pos.kind == GOPC_GOLF_TABLEAU &&
                      pos.column == col && pos.index == i);
            }
        }
        for (uint8_t i = size; i < 54; ++i) {
            CHECK(s.position[i] == GOPC_POSITION_OUTSIDE);
            CHECK(!golf_get_position(&s, i, &pos));
        }
        CHECK(!golf_get_position(NULL, 0, &pos) && !golf_get_position(&s, 54, &pos));
        CHECK(!golf_get_position(&s, 0, NULL));
        CHECK(pos.kind == GOPC_GOLF_TABLEAU && pos.column == 6 && pos.index == 4);
        CHECK(golf_tableau_count(&s, 7) == 0);
        CHECK(!golf_tableau_card_at(&s, 7, 0, &id) && !golf_tableau_card_at(&s, 0, UINT8_MAX, &id));
        CHECK(!golf_tableau_card_at(&s, 0, 0, NULL) && !golf_hand_top(&s, NULL) && id == 35);
        CHECK(golf_stock_count(&s) == size - 36 && golf_can_draw(&s));
        gopc_state next = golf_do_draw(&s);
        CHECK(golf_get_position(&s, size - 1, &pos) && pos.kind == GOPC_GOLF_STOCK &&
              pos.index == size - 37 && pos.column == 0);
        CHECK(golf_get_position(&next, size - 1, &pos) && pos.kind == GOPC_GOLF_HAND && pos.index == 1);
        CHECK(golf_get_position(&next, 0, &pos) && pos.kind == GOPC_GOLF_HAND && pos.index == 0);
        CHECK(golf_hand_top(&next, &id) && id == size - 1);
        CHECK(golf_hand_top(&s, &id) && id == 0);
    }
    gopc_state before = s;
    CHECK(!golf_deal(NULL, 54, s.rule, &s) && !golf_deal(deck, 54, s.rule, NULL));
    CHECK(!golf_deal(deck, 51, s.rule, &s) && !golf_deal(deck, 55, s.rule, &s));
    CHECK(!golf_deal(deck, 54, 8, &s));
    deck[52] = 53;
    CHECK(!golf_deal(deck, 53, s.rule, &s) && !golf_deal(deck, 54, s.rule, &s));
    deck[52] = 52;
    CHECK(memcmp(&s, &before, sizeof s) == 0);
}

static void check_moves(uint8_t *deck)
{
    gopc_state s;
    uint8_t id = 0;
    CHECK(golf_deal(deck, 52, GOPC_RULE_GOLF_NO_LOOP, &s));
    CHECK(!golf_can_move_to_hand(&s, 4) && !golf_can_move_to_hand(&s, 52));
    CHECK(golf_can_move_to_hand(&s, 5));
    s = golf_do_move_to_hand(&s, 5);
    CHECK(golf_tableau_count(&s, 0) == 4 && golf_hand_top(&s, &id) && id == 5);
    CHECK(!golf_tableau_card_at(&s, 0, 4, &id) && id == 5);
    CHECK(!golf_can_move_to_hand(&s, 4) && !golf_can_move_to_hand(&s, 5));

    deck[5] = 48;
    deck[48] = 5;
    CHECK(golf_deal(deck, 52, GOPC_RULE_GOLF_NO_LOOP, &s));
    CHECK(!golf_can_move_to_hand(&s, 48));
    CHECK(golf_deal(deck, 52, GOPC_RULE_GOLF_LOOP, &s));
    CHECK(golf_can_move_to_hand(&s, 48));
    deck[0] = 48;
    deck[5] = 0;
    CHECK(golf_deal(deck, 52, GOPC_RULE_GOLF_LOOP, &s));
    CHECK(golf_can_move_to_hand(&s, 0));
    CHECK(golf_deal(deck, 52, GOPC_RULE_GOLF_NO_LOOP, &s));
    CHECK(!golf_can_move_to_hand(&s, 0));

    deck[5] = 52;
    deck[52] = 0;
    CHECK(golf_deal(deck, 54, GOPC_RULE_GOLF_NO_LOOP, &s));
    CHECK(golf_can_move_to_hand(&s, 52));
    s = golf_do_move_to_hand(&s, 52);
    CHECK(golf_can_move_to_hand(&s, 4));
    s = golf_do_draw(&s);
    CHECK(golf_hand_top(&s, &id) && id == 53 && golf_can_move_to_hand(&s, 10));
}

static void check_outcomes(void)
{
    gopc_state s;
    memset(s.position, GOPC_POSITION_OUTSIDE, sizeof s.position);
    s.rule = GOPC_RULE_GOLF_NO_LOOP;
    for (uint8_t i = 0; i < 51; ++i)
        s.position[i] = 0x50 + i;
    s.position[51] = 0;
    CHECK(!golf_can_draw(&s) && !golf_is_won(&s) && golf_is_lost(&s));
    s.position[50] = 0x30;
    CHECK(!golf_is_lost(&s));
    s.position[50] = s.position[44];
    s.position[44] = 0x50 + 50;
    CHECK(!golf_is_lost(&s) && golf_can_move_to_hand(&s, 51));
    s = golf_do_move_to_hand(&s, 51);
    CHECK(golf_is_won(&s) && !golf_is_lost(&s));
}

int main(void)
{
    uint8_t deck[54];
    for (uint8_t i = 0; i < 54; ++i)
        deck[i] = i;
    check_deal(deck);
    check_moves(deck);
    check_outcomes();
    return 0;
}
