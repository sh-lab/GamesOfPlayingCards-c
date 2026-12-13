#include "check.h"
#include "gopc/card.h"
#include "gopc/beleaguered_castle.h"
#include <string.h>

int main(void)
{
    uint8_t deck[52], id = GOPC_CARD_INVALID;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = (i + 19) % 52; /* Aces in the middle must not disturb deal order. */
    gopc_state s;
    CHECK(beleaguered_castle_deal(deck, 52, GOPC_RULE_BELEAGUERED_CASTLE_STANDARD, &s));
    CHECK(s.rule == GOPC_RULE_BELEAGUERED_CASTLE_STANDARD);
    CHECK(s.position[52] == GOPC_POSITION_OUTSIDE && s.position[53] == GOPC_POSITION_OUTSIDE);
    beleaguered_castle_position p = {.kind = GOPC_BELEAGUERED_CASTLE_FOUNDATION, .column = 2, .index = 7, .suit = 1};
    CHECK(!beleaguered_castle_get_position(NULL, 0, &p) && !beleaguered_castle_get_position(&s, 0, NULL));
    CHECK(!beleaguered_castle_get_position(&s, 53, &p) && !beleaguered_castle_get_position(&s, 54, &p));
    CHECK(p.kind == GOPC_BELEAGUERED_CASTLE_FOUNDATION && p.column == 2 && p.index == 7 && p.suit == 1);
    for (uint8_t suit = 0; suit < 4; ++suit) {
        CHECK(beleaguered_castle_foundation_top(&s, suit, &id) && id == suit);
        CHECK(beleaguered_castle_get_position(&s, id, &p) && p.kind == GOPC_BELEAGUERED_CASTLE_FOUNDATION);
        CHECK(p.suit == suit && p.index == 0 && p.column == 0);
    }
    uint8_t n = 0;
    for (uint8_t col = 0; col < 8; ++col) {
        CHECK(beleaguered_castle_tableau_count(&s, col) == 6);
        for (uint8_t d = 0; d < 6; ++d) {
            while (deck[n] < 4)
                ++n;
            CHECK(beleaguered_castle_tableau_card_at(&s, col, d, &id) && id == deck[n++]);
            CHECK(s.position[id] == d * 8 + col);
            CHECK(beleaguered_castle_get_position(&s, id, &p) && p.kind == GOPC_BELEAGUERED_CASTLE_TABLEAU);
            CHECK(p.column == col && p.index == d && p.suit == 0);
        }
    }
    id = 200;
    CHECK(!beleaguered_castle_foundation_top(&s, 4, &id));
    CHECK(!beleaguered_castle_tableau_card_at(&s, 0, 32, &id) && id == 200);
    CHECK(!beleaguered_castle_tableau_card_at(&s, 8, 0, &id));
    CHECK(!beleaguered_castle_tableau_card_at(&s, 0, 0, NULL) && beleaguered_castle_tableau_count(&s, 8) == 0);
    gopc_state original = s;
    CHECK(!beleaguered_castle_deal(deck, 53, s.rule, &s) && !beleaguered_castle_deal(deck, 52, 0, &s));
    CHECK(!beleaguered_castle_deal(NULL, 52, s.rule, &s) && !beleaguered_castle_deal(deck, 52, s.rule, NULL));
    deck[51] = 53;
    CHECK(!beleaguered_castle_deal(deck, 52, s.rule, &s));
    deck[51] = 0;
    CHECK(!beleaguered_castle_deal(deck, 52, s.rule, &s) && memcmp(&s, &original, sizeof s) == 0);

    /* Two columns with the top spade six and club seven; keep all other cards in play. */
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    deck[9] = 20;
    deck[20] = 9;
    deck[15] = 26;
    deck[26] = 15;
    CHECK(beleaguered_castle_deal(deck, 52, s.rule, &s));
    CHECK(!beleaguered_castle_can_move_to_foundation(&s, 4) && !beleaguered_castle_can_move_to_tableau(&s, 4, 1));
    CHECK(!beleaguered_castle_can_move_to_tableau(&s, 20, 0) && !beleaguered_castle_can_move_to_tableau(&s, 20, 8));
    CHECK(!beleaguered_castle_can_move_to_tableau(&s, 52, 1));
    CHECK(!beleaguered_castle_can_move_to_foundation(&s, 0) && !beleaguered_castle_can_move_to_foundation(&s, 20));
    CHECK(beleaguered_castle_can_move_to_tableau(&s, 20, 1));
    gopc_state next = beleaguered_castle_do_move_to_tableau(&s, 20, 1);
    CHECK(s.position[20] == 40 && next.position[20] == 49);
    CHECK(beleaguered_castle_get_position(&next, 20, &p) && p.kind == GOPC_BELEAGUERED_CASTLE_TABLEAU);
    CHECK(p.column == 1 && p.index == 6);
    CHECK(beleaguered_castle_tableau_count(&next, 0) == 5 && beleaguered_castle_tableau_count(&next, 1) == 7);

    memset(s.position, 0xB0, 52);
    s.position[48] = 0;
    s.position[44] = 8;
    CHECK(beleaguered_castle_can_move_to_tableau(&s, 44, 1));
    s = beleaguered_castle_do_move_to_tableau(&s, 44, 1);
    CHECK(!beleaguered_castle_is_won(&s) && !beleaguered_castle_is_lost(&s));
    CHECK(beleaguered_castle_can_move_to_foundation(&s, 44) && !beleaguered_castle_can_move_to_foundation(&s, 48));
    s = beleaguered_castle_do_move_to_foundation(&s, 44);
    CHECK(beleaguered_castle_foundation_top(&s, 0, &id) && id == 44);
    CHECK(beleaguered_castle_can_move_to_foundation(&s, 48));
    s = beleaguered_castle_do_move_to_foundation(&s, 48);
    CHECK(beleaguered_castle_get_position(&s, 44, &p) && p.kind == GOPC_BELEAGUERED_CASTLE_FOUNDATION);
    CHECK(p.suit == 0 && p.index == 11 && p.column == 0);
    CHECK(beleaguered_castle_is_won(&s) && !beleaguered_castle_is_lost(&s));

    /* Deal four kings and four tens at the tips with the twos buried. */
    uint8_t buried = 0;
    for (uint8_t i = 4; i < 52; ++i) {
        if (i >= 48)
            s.position[i] = 40 + i - 48;
        else if (i >= 36 && i < 40)
            s.position[i] = 44 + i - 36;
        else
            s.position[i] = buried++;
    }
    CHECK(!beleaguered_castle_is_won(&s) && beleaguered_castle_is_lost(&s));
    return 0;
}
