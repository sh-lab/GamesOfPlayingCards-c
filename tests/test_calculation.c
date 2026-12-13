#include "check.h"
#include "gopc/card.h"
#include "gopc/calculation_moves.h"
#include <string.h>

static void check_position(const calculation_state *s, uint8_t id, calculation_position_kind kind,
                           uint8_t column, uint8_t index)
{
    calculation_position p = {GOPC_CALCULATION_STOCK, 99, 99};
    CHECK(calculation_get_position(s, id, &p));
    CHECK(p.kind == kind && p.column == column && p.index == index);
    if (kind == GOPC_CALCULATION_TABLEAU) {
        uint8_t card;
        CHECK(calculation_tableau_card_at(s, p.column, p.index, &card) && card == id);
    }
}

static void check_deal_and_blocked_column(void)
{
    uint8_t deck[52], id = 0, rank = 0;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    calculation_state s;
    CHECK(calculation_deal(deck, 52, GOPC_RULE_CALCULATION_STANDARD, &s));
    check_position(&s, 51, GOPC_CALCULATION_STOCK, 0, 46);
    check_position(&s, 1, GOPC_CALCULATION_WASTE, 0, 0);
    calculation_position p = {GOPC_CALCULATION_TABLEAU, 3, 5};
    CHECK(!calculation_get_position(NULL, 0, &p) && !calculation_get_position(&s, 0, NULL));
    CHECK(!calculation_get_position(&s, 52, &p) && !calculation_get_position(&s, 54, &p));
    CHECK(p.kind == GOPC_CALCULATION_TABLEAU && p.column == 3 && p.index == 5);
    CHECK(s.base.position[52] == GOPC_POSITION_OUTSIDE && s.base.position[53] == GOPC_POSITION_OUTSIDE);
    for (uint8_t col = 0; col < 4; ++col) {
        CHECK(calculation_foundation_top(&s, col, &id) && id == 4 * col);
        CHECK(calculation_next_rank(&s, col, &rank) && rank == 2 * (col + 1));
        CHECK(!calculation_tableau_card_at(&s, col, 0, &id));
    }
    CHECK(!calculation_foundation_top(&s, 4, &id) && !calculation_foundation_top(&s, 0, NULL));
    CHECK(!calculation_next_rank(&s, 4, &rank) && !calculation_next_rank(&s, 0, NULL) && rank == 8);
    CHECK(calculation_stock_count(&s) == 47 && !calculation_can_draw(&s));
    CHECK(calculation_waste_top(&s, &id) && id == 1);
    calculation_move moves[4];
    CHECK(calculation_get_legal_moves(&s, moves, 4) == 4);
    for (uint8_t col = 0; col < 4; ++col) {
        CHECK(moves[col].kind == GOPC_CALCULATION_MOVE_TO_TABLEAU &&
              moves[col].card_id == id && moves[col].dest_column == col);
        calculation_state moved = calculation_do_move(&s, moves[col]);
        CHECK(calculation_tableau_card_at(&moved, col, 0, &id) && id == 1);
    }
    CHECK(!calculation_can_move_to_foundation(&s, 1, 0));
    CHECK(!calculation_can_move_to_tableau(&s, 51, 0));
    CHECK(!calculation_can_move_to_tableau(&s, 1, 4));
    CHECK(!calculation_can_move_to_foundation(&s, GOPC_CARD_INVALID, 0));
    calculation_state before = s;
    CHECK(!calculation_deal(NULL, 52, s.base.rule, &s) && !calculation_deal(deck, 52, s.base.rule, NULL));
    CHECK(!calculation_deal(deck, 53, s.base.rule, &s) && !calculation_deal(deck, 52, 0, &s));
    deck[51] = 52;
    CHECK(!calculation_deal(deck, 52, s.base.rule, &s));
    deck[51] = 0;
    CHECK(!calculation_deal(deck, 52, s.base.rule, &s));
    CHECK(memcmp(&s, &before, sizeof s) == 0);

    for (uint8_t n = 0; n < 48; ++n) {
        CHECK(calculation_waste_top(&s, &id));
        CHECK(calculation_can_move_to_tableau(&s, id, 3));
        s = calculation_do_move_to_tableau(&s, id, 3);
        CHECK(s.base.position[id] == 4 * n + 3 && calculation_tableau_count(&s, 3) == n + 1);
        CHECK(!calculation_waste_top(&s, &id) && !calculation_can_move_to_tableau(&s, id, 2));
        if (n < 47) {
            CHECK(calculation_can_draw(&s) && !calculation_is_lost(&s));
            s = calculation_do_draw(&s);
            if (!n)
                CHECK(calculation_waste_top(&s, &id) && id == 51);
        }
    }
    CHECK(calculation_tableau_card_at(&s, 3, 47, &id) && id == 2);
    check_position(&s, id, GOPC_CALCULATION_TABLEAU, 3, 47);
    CHECK(!calculation_tableau_card_at(&s, 3, 48, &id) && !calculation_tableau_card_at(&s, 4, 0, &id));
    CHECK(!calculation_tableau_card_at(&s, 3, UINT8_MAX, &id) && id == 2);
    CHECK(!calculation_can_move_to_foundation(&s, 5, 0));
    CHECK(!calculation_can_draw(&s) && calculation_is_lost(&s) && !calculation_is_won(&s));
}

static void check_winning_deal(void)
{
    /* Each suit supplies one foundation. Arrange draws in each column's build order. */
    uint8_t deck[52], order[48], i = 0;
    for (uint8_t col = 0; col < 4; ++col) {
        deck[col] = col * 4 + col;
        for (uint8_t n = 2; n <= 13; ++n)
            order[i++] = (((col + 1) * n - 1) % 13) * 4 + col;
    }
    deck[4] = order[0];
    for (i = 1; i < 48; ++i)
        deck[52 - i] = order[i];
    calculation_state s;
    CHECK(calculation_deal(deck, 52, GOPC_RULE_CALCULATION_STANDARD, &s));
    for (i = 0; i < 48; ++i) {
        uint8_t col = i / 12, id, rank;
        if (i) {
            CHECK(calculation_can_draw(&s));
            CHECK_DISPATCH(calculation, s, calculation_do_draw(&s),
                           (calculation_move){GOPC_CALCULATION_MOVE_DRAW, GOPC_CARD_INVALID, 0});
            s = calculation_do_draw(&s);
        }
        CHECK(calculation_waste_top(&s, &id) && id == order[i]);
        CHECK(calculation_next_rank(&s, col, &rank) && rank == id / 4 + 1);
        CHECK(calculation_can_move_to_foundation(&s, id, col));
        if (i % 2) {
            s = calculation_do_move_to_tableau(&s, id, 1);
            CHECK(!calculation_is_lost(&s) && calculation_can_move_to_foundation(&s, id, col));
        }
        CHECK_DISPATCH(calculation, s, calculation_do_move_to_foundation(&s, id, col),
                       (calculation_move){GOPC_CALCULATION_MOVE_TO_FOUNDATION, id, col});
        s = calculation_do_move_to_foundation(&s, id, col);
        check_position(&s, id, GOPC_CALCULATION_FOUNDATION, col, i % 12 + 1);
        CHECK(calculation_foundation_top(&s, col, &id) && id == order[i]);
        if (rank == 13)
            CHECK(!calculation_next_rank(&s, col, &rank) && rank == 13);
    }
    CHECK(calculation_is_won(&s) && !calculation_is_lost(&s));
}

int main(void)
{
    check_deal_and_blocked_column();
    check_winning_deal();
    return 0;
}
