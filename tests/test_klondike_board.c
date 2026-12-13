#include "check.h"
#include "gopc/klondike.h"
#include <string.h>

int main(void)
{
    uint8_t deck[52], id = 200;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    klondike_state s;
    for (uint8_t rule = 1; rule <= 4; ++rule) {
        CHECK(klondike_deal(deck, 52, rule, &s));
        CHECK(s.base.rule == rule);
        CHECK(s.base.position[52] == GOPC_POSITION_OUTSIDE && s.base.position[53] == GOPC_POSITION_OUTSIDE);
        CHECK(klondike_stock_count(&s) == 24);
        CHECK(!klondike_waste_top(&s, &id));
        for (uint8_t suit = 0; suit < 4; ++suit)
            CHECK(!klondike_foundation_top(&s, suit, &id));
        uint8_t expected = 0;
        for (uint8_t c = 0; c < 7; ++c) {
            CHECK(klondike_tableau_count(&s, c) == c + 1);
            for (uint8_t i = 0; i <= c; ++i, ++expected) {
                bool up;
                CHECK(klondike_tableau_card_at(&s, c, i, &id, &up));
                CHECK(id == expected && up == (i == c));
                CHECK(s.base.position[id] == (up ? 0x80 + c : 0x40 + 8*c + i));
            }
        }
        for (uint8_t i = 28; i < 52; ++i)
            CHECK(s.base.position[i] == i - 28);
    }

    klondike_state original = s;
    CHECK(!klondike_deal(NULL, 52, 1, &s));
    CHECK(!klondike_deal(deck, 52, 1, NULL));
    CHECK(!klondike_deal(deck, 51, 1, &s));
    CHECK(!klondike_deal(deck, 53, 1, &s));
    CHECK(!klondike_deal(deck, 52, 0, &s));
    CHECK(!klondike_deal(deck, 52, 5, &s));
    deck[51] = 0;
    CHECK(!klondike_deal(deck, 52, 1, &s));
    deck[51] = 52;
    CHECK(!klondike_deal(deck, 52, 1, &s));
    CHECK(memcmp(&s, &original, sizeof s) == 0);

    id = 200;
    bool up = false;
    CHECK(klondike_tableau_count(&s, 7) == 0);
    CHECK(!klondike_tableau_card_at(&s, 7, 0, &id, &up));
    CHECK(!klondike_tableau_card_at(&s, 0, 1, &id, &up));
    CHECK(!klondike_tableau_card_at(&s, 0, 0, NULL, &up));
    CHECK(!klondike_tableau_card_at(&s, 0, 0, &id, NULL));
    CHECK(!klondike_foundation_top(&s, 4, &id));
    CHECK(!klondike_waste_top(&s, &id));
    CHECK(id == 200 && !up);
    s = klondike_do_draw(&s);
    CHECK(!klondike_waste_top(&s, NULL));
    s = klondike_do_move_to_foundation(&s, 0);
    CHECK(!klondike_foundation_top(&s, 0, NULL));
}
