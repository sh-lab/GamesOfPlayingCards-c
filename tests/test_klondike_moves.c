#include "check.h"
#include "gopc/klondike.h"
#include <string.h>

static void check_draws(uint8_t *deck, uint8_t rule)
{
    gopc_state s;
    CHECK(klondike_deal(deck, 52, rule, &s));
    gopc_state original = s;
    uint8_t step = rule >= 3 ? 3 : 1;
    CHECK(!klondike_can_redeal(&s));
    gopc_state next = klondike_do_draw(&s);
    CHECK(memcmp(&original, &s, sizeof s) == 0);
    for (int n = 24 - step;; n -= step) {
        uint8_t id;
        CHECK(klondike_stock_count(&next) == n);
        CHECK(klondike_waste_top(&next, &id) && id == 28 + n);
        if (!n) break;
        CHECK(klondike_can_draw(&next));
        next = klondike_do_draw(&next);
    }
    CHECK(!klondike_can_draw(&next));
    CHECK(klondike_can_redeal(&next) == (rule == 2 || rule == 4));
    if (klondike_can_redeal(&next)) {
        gopc_state reset = klondike_do_redeal(&next);
        CHECK(memcmp(&original, &reset, sizeof reset) == 0);
        CHECK(klondike_stock_count(&next) == 0);
    }
}

int main(void)
{
    uint8_t deck[52], id;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    for (uint8_t rule = 1; rule <= 4; ++rule)
        check_draws(deck, rule);
    gopc_state s;
    CHECK(klondike_deal(deck, 52, GOPC_RULE_KLONDIKE_DRAW3_UNLIMITED_REDEAL, &s));
    CHECK(!klondike_can_move_to_foundation(&s, 1)); /* hidden ace */
    CHECK(klondike_can_move_to_foundation(&s, 0));
    gopc_state next = klondike_do_move_to_foundation(&s, 0);
    CHECK(s.position[0] == 0x80 && klondike_tableau_count(&next, 0) == 0);
    CHECK(!klondike_can_move_to_tableau(&next, 5, 0));
    CHECK(!klondike_can_move_to_tableau(&next, 49, 0)); /* stock king */
    next = klondike_do_draw(&next);
    CHECK(!klondike_can_move_to_tableau(&next, 51, 0)); /* buried waste king */
    CHECK(klondike_can_move_to_tableau(&next, 49, 0));
    next = klondike_do_move_to_tableau(&next, 49, 0);
    CHECK(klondike_waste_top(&next, &id) && id == 50);
    while (klondike_can_draw(&next)) next = klondike_do_draw(&next);
    next = klondike_do_redeal(&next);
    CHECK(klondike_stock_count(&next) == 23);
    while (klondike_stock_count(&next) > 2) next = klondike_do_draw(&next);
    CHECK(klondike_stock_count(&next) == 2);
    next = klondike_do_draw(&next);
    CHECK(!klondike_can_draw(&next) && klondike_waste_top(&next, &id) && id == 28);

    /* Provide a black three and a second red two as destinations. */
    deck[14] = 8; deck[8] = 14;
    deck[20] = 7; deck[7] = 20;
    CHECK(klondike_deal(deck, 52, 1, &s));
    CHECK(!klondike_can_move_to_tableau(&s, 0, 0));
    CHECK(!klondike_can_move_to_tableau(&s, 0, 4)); /* wrong rank */
    CHECK(!klondike_can_move_to_tableau(&s, 8, 7));
    CHECK(!klondike_can_move_to_tableau(&s, 255, 0));
    CHECK(!klondike_can_move_to_foundation(&s, 52));
    CHECK(klondike_can_move_to_tableau(&s, 0, 2));
    next = klondike_do_move_to_tableau(&s, 0, 2);
    CHECK(s.position[0] == 0x80 && next.position[0] == 0x82);
    CHECK(klondike_can_move_to_tableau(&next, 5, 4));
    next = klondike_do_move_to_tableau(&next, 5, 4);
    CHECK(next.position[4] == 0x82 && next.position[3] == 0x50);
    CHECK(next.position[5] == 0x84 && next.position[0] == 0x84);
    bool up;
    CHECK(klondike_tableau_card_at(&next, 4, 5, &id, &up) && up && id == 5);
    CHECK(!klondike_can_move_to_tableau(&next, 0, 2)); /* same color */
    CHECK(klondike_can_move_to_tableau(&next, 0, 5));
    next = klondike_do_move_to_tableau(&next, 0, 5);
    CHECK(next.position[5] == 0x84 && next.position[0] == 0x85);
    CHECK(!klondike_can_move_to_foundation(&next, 5)); /* missing heart ace */
    CHECK(klondike_can_move_to_foundation(&next, 2));
    next = klondike_do_move_to_foundation(&next, 2);
    CHECK(next.position[1] == 0x81);
    CHECK(klondike_can_move_to_foundation(&next, 1));
    next = klondike_do_move_to_foundation(&next, 1);
    CHECK(klondike_can_move_to_foundation(&next, 5));
    next = klondike_do_move_to_foundation(&next, 5);
    CHECK(klondike_foundation_top(&next, 1, &id) && id == 5);
    CHECK(!klondike_can_move_to_tableau(&next, 1, 2)); /* buried foundation ace */
}
