#include "check.h"
#include "gopc/card.h"
#include "gopc/canfield.h"
#include <string.h>

static void check_position(const gopc_state *s, uint8_t id, canfield_position_kind kind,
                           uint8_t column, uint8_t index, uint8_t suit)
{
    canfield_position p = {GOPC_CANFIELD_WASTE, 99, 99, 99};
    CHECK(canfield_get_position(s, id, &p));
    CHECK(p.kind == kind && p.column == column && p.index == index && p.suit == suit);
    if (kind == GOPC_CANFIELD_TABLEAU) {
        uint8_t card;
        CHECK(canfield_tableau_card_at(s, p.column, p.index, &card) && card == id);
    }
}

static void check_deal_and_draw(uint8_t *deck)
{
    gopc_state s;
    uint8_t id = GOPC_CARD_INVALID;
    CHECK(canfield_deal(deck, 52, GOPC_RULE_CANFIELD_STANDARD, &s));
    check_position(&s, 8, GOPC_CANFIELD_RESERVE, 0, 8, 0);
    check_position(&s, 13, GOPC_CANFIELD_FOUNDATION, 0, 0, 1);
    check_position(&s, 51, GOPC_CANFIELD_STOCK, 0, 33, 0);
    canfield_position p = {GOPC_CANFIELD_TABLEAU, 3, 5, 1};
    CHECK(!canfield_get_position(NULL, 0, &p) && !canfield_get_position(&s, 0, NULL));
    CHECK(!canfield_get_position(&s, 53, &p) && !canfield_get_position(&s, GOPC_CARD_INVALID, &p));
    CHECK(p.kind == GOPC_CANFIELD_TABLEAU && p.column == 3 && p.index == 5 && p.suit == 1);
    CHECK(s.position[52] == GOPC_POSITION_OUTSIDE && s.position[53] == GOPC_POSITION_OUTSIDE);
    CHECK(canfield_foundation_base_rank(&s) == 4);
    CHECK(canfield_stock_count(&s) == 34 && canfield_reserve_count(&s) == 13 && !canfield_waste_count(&s));
    CHECK(!canfield_waste_top(&s, &id) && id == GOPC_CARD_INVALID && !canfield_can_redeal(&s));
    CHECK(canfield_reserve_top(&s, &id) && id == 12 && !canfield_reserve_top(&s, NULL));
    CHECK(canfield_foundation_top(&s, 1, &id) && id == 13);
    CHECK(!canfield_foundation_top(&s, 0, &id) && !canfield_foundation_top(&s, 4, &id) && id == 13);
    CHECK(canfield_tableau_count(&s, 3) == 1 && canfield_tableau_count(&s, 4) == 0);
    CHECK(canfield_tableau_card_at(&s, 3, 0, &id) && id == 17);
    CHECK(!canfield_tableau_card_at(&s, 3, 1, &id) && !canfield_tableau_card_at(&s, 4, 0, &id));
    CHECK(!canfield_tableau_card_at(&s, 3, 0, NULL) && id == 17);
    gopc_state before = s;
    CHECK(!canfield_deal(NULL, 52, s.rule, &s) && !canfield_deal(deck, 52, s.rule, NULL));
    CHECK(!canfield_deal(deck, 51, s.rule, &s) && !canfield_deal(deck, 52, 0, &s));
    deck[51] = 52;
    CHECK(!canfield_deal(deck, 52, s.rule, &s));
    deck[51] = 12;
    CHECK(!canfield_deal(deck, 52, s.rule, &s));
    deck[51] = 51;
    CHECK(memcmp(&s, &before, sizeof s) == 0);
    CHECK(canfield_can_move_to_foundation(&s, 12) && canfield_can_move_to_foundation(&s, 14));
    CHECK(!canfield_can_move_to_foundation(&s, 11));
    CHECK(!canfield_can_move_to_foundation(&s, GOPC_CARD_INVALID));
    CHECK(!canfield_can_move_to_tableau(&s, 13, 0) && !canfield_can_move_to_tableau(&s, 14, 4));
    CHECK(canfield_can_move_to_tableau(&s, 12, 3) && !canfield_can_move_to_tableau(&s, 12, 2));
    gopc_state next = canfield_do_move_to_tableau(&s, 12, 3);
    CHECK(next.position[12] == 17 && canfield_reserve_count(&next) == 12);
    CHECK(memcmp(&s, &before, sizeof s) == 0);
    s = canfield_do_move_to_foundation(&s, 14);
    CHECK(canfield_tableau_card_at(&s, 0, 0, &id) && id == 12 && canfield_reserve_count(&s) == 12);
    CHECK(canfield_foundation_top(&s, 2, &id) && id == 14);
    do {
        CHECK(canfield_can_draw(&s));
        s = canfield_do_draw(&s);
        if (canfield_waste_count(&s) == 3)
            CHECK(canfield_waste_top(&s, &id) && id == 49 && s.position[51] == 0x90 && s.position[50] == 0x91);
    } while (canfield_can_draw(&s));
    check_position(&s, 50, GOPC_CANFIELD_WASTE, 0, 1, 0);
    CHECK(canfield_waste_count(&s) == 34 && canfield_waste_top(&s, &id) && id == 18);
    CHECK(canfield_can_redeal(&s));
    s = canfield_do_redeal(&s);
    CHECK(canfield_stock_count(&s) == 34 && !canfield_waste_count(&s));
    for (uint8_t i = 18; i < 52; ++i)
        CHECK(s.position[i] == before.position[i]);
}

static void place(uint8_t *deck, uint8_t index, uint8_t id)
{
    uint8_t i = 0;
    while (deck[i] != id)
        ++i;
    deck[i] = deck[index];
    deck[index] = id;
}

static void check_tableau(uint8_t *deck)
{
    place(deck, 11, 51);
    place(deck, 12, 2);
    place(deck, 14, 0);
    place(deck, 15, 49);
    place(deck, 16, 44);
    place(deck, 17, 5);
    gopc_state s;
    uint8_t id;
    CHECK(canfield_deal(deck, 52, GOPC_RULE_CANFIELD_STANDARD, &s));
    CHECK(canfield_can_move_to_tableau(&s, 44, 1));
    s = canfield_do_move_to_tableau(&s, 44, 1);
    CHECK(s.position[44] == 49 && s.position[2] == 0x42);
    check_position(&s, 44, GOPC_CANFIELD_TABLEAU, 1, 1, 0);
    CHECK(canfield_can_move_to_tableau(&s, 49, 0));
    s = canfield_do_move_to_tableau(&s, 49, 0);
    CHECK(canfield_tableau_count(&s, 0) == 3 && canfield_tableau_card_at(&s, 0, 2, &id) && id == 44);
    CHECK(s.position[49] == 0 && s.position[51] == 0x41);
    check_position(&s, 44, GOPC_CANFIELD_TABLEAU, 0, 2, 0);
    CHECK(!canfield_can_move_to_tableau(&s, 49, 2)); /* Cannot take a middle suffix onto another ace. */
    CHECK(!canfield_can_move_to_tableau(&s, 0, 0));
    CHECK(canfield_can_move_to_tableau(&s, 0, 3));
    CHECK(canfield_can_move_to_tableau(&s, 44, 1));
    gopc_state next = canfield_do_move_to_tableau(&s, 44, 1);
    CHECK(next.position[44] == 51 && canfield_tableau_count(&next, 0) == 2);
    s.position[44] = s.position[45];
    s.position[45] = 49;
    CHECK(!canfield_can_move_to_tableau(&s, 0, 3)); /* Same-color link within the pile. */
}

static void check_redeal_lookahead(void)
{
    gopc_state s;
    memset(s.position, GOPC_POSITION_OUTSIDE, sizeof s.position);
    s.rule = GOPC_RULE_CANFIELD_STANDARD;
    for (uint8_t i = 0; i < 36; ++i)
        s.position[i] = i == 0 ? 0xc0 : 0xc1; /* All suits A to 9. */
    for (uint8_t col = 0; col < 4; ++col) {
        s.position[40 + col] = 0x40 + col; /* Jacks cannot stack on each other. */
        s.position[44 + col] = 0x53 + col;
    }
    for (uint8_t i = 0; i < 3; ++i)
        s.position[37 + i] = 0x50 + i;
    s.position[48] = 0x90;
    s.position[49] = 0x91;
    s.position[36] = 0x92;
    s.position[50] = 0x93;
    s.position[51] = 0x60;
    gopc_state before = s;
    CHECK(!canfield_can_move_to_foundation(&s, 36) && !canfield_is_lost(&s));
    CHECK(memcmp(&s, &before, sizeof s) == 0);
    gopc_state trial = canfield_do_draw(&s);
    trial = canfield_do_redeal(&trial);
    trial = canfield_do_draw(&trial);
    CHECK(canfield_can_move_to_foundation(&trial, 36));
    trial = canfield_do_draw(&trial);
    CHECK(!canfield_stock_count(&trial) && canfield_waste_count(&trial) == 5 && trial.position[51] == 0x94);
    s.position[36] = s.position[44];
    s.position[44] = 0x92;
    CHECK(!canfield_is_won(&s) && canfield_is_lost(&s));
}

static void check_wrap_and_win(void)
{
    gopc_state s;
    memset(s.position, 0xc1, 52);
    s.rule = GOPC_RULE_CANFIELD_STANDARD;
    s.position[52] = s.position[53] = GOPC_POSITION_OUTSIDE;
    s.position[5] = 0xc0; /* Base rank 2: ace completes the foundation. */
    s.position[0] = 0x90;
    uint8_t id;
    CHECK(canfield_foundation_top(&s, 0, &id) && id == 48);
    CHECK(canfield_can_move_to_tableau(&s, 0, 2));
    s = canfield_do_move_to_tableau(&s, 0, 2);
    CHECK(canfield_can_move_to_foundation(&s, 0) && !canfield_is_lost(&s));
    s = canfield_do_move_to_foundation(&s, 0);
    check_position(&s, 0, GOPC_CANFIELD_FOUNDATION, 0, 12, 0);
    CHECK(canfield_foundation_top(&s, 0, &id) && id == 0 && canfield_foundation_base_rank(&s) == 2);
    CHECK(canfield_is_won(&s) && !canfield_is_lost(&s));
}

int main(void)
{
    uint8_t deck[52];
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    check_deal_and_draw(deck);
    check_tableau(deck);
    check_redeal_lookahead();
    check_wrap_and_win();
    return 0;
}
