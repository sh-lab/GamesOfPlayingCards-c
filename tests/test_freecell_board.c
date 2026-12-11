#include "check.h"
#include "gopc/freecell.h"
#include <string.h>

int main(void)
{
    uint8_t deck[52], id = 255;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    gopc_state s;
    CHECK(freecell_deal(deck, 52, GOPC_RULE_FREECELL_STANDARD, &s));
    CHECK(s.rule == GOPC_RULE_FREECELL_STANDARD && s.position[52] == 255 && s.position[53] == 255);
    uint8_t expected = 0;
    for (uint8_t col = 0; col < 8; ++col) {
        uint8_t height = col < 4 ? 7 : 6;
        CHECK(freecell_tableau_count(&s, col) == height);
        for (uint8_t i = 0; i < height; ++i) {
            CHECK(freecell_tableau_card_at(&s, col, i, &id) && id == expected++);
            CHECK(s.position[id] == 8 * i + col);
        }
        CHECK(!freecell_tableau_card_at(&s, col, height, &id));
    }
    for (uint8_t i = 0; i <= 4; ++i) {
        CHECK(!freecell_cell_card(&s, i, &id));
        CHECK(!freecell_foundation_top(&s, i, &id));
    }
    CHECK(!freecell_tableau_card_at(&s, 8, 0, &id));
    CHECK(!freecell_tableau_card_at(&s, 0, 32, &id));
    CHECK(!freecell_tableau_card_at(&s, 0, 0, NULL));
    CHECK(freecell_tableau_count(&s, 8) == 0 && id == 51);

    gopc_state original = s;
    CHECK(!freecell_deal(NULL, 52, s.rule, &s));
    CHECK(!freecell_deal(deck, 52, s.rule, NULL));
    CHECK(!freecell_deal(deck, 51, s.rule, &s));
    CHECK(!freecell_deal(deck, 52, 4, &s));
    deck[51] = 52;
    CHECK(!freecell_deal(deck, 52, s.rule, &s));
    deck[51] = 0;
    CHECK(!freecell_deal(deck, 52, s.rule, &s));
    CHECK(memcmp(&s, &original, sizeof s) == 0);
    return 0;
}
