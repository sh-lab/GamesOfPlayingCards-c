#include "check.h"
#include "gopc/card.h"
#include "gopc/freecell.h"
#include <string.h>

int main(void)
{
    uint8_t deck[52], id = GOPC_CARD_INVALID;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    freecell_state s;
    CHECK(freecell_deal(deck, 52, GOPC_RULE_FREECELL_STANDARD, &s));
    CHECK(s.base.rule == GOPC_RULE_FREECELL_STANDARD);
    CHECK(s.base.position[52] == GOPC_POSITION_OUTSIDE && s.base.position[53] == GOPC_POSITION_OUTSIDE);
    freecell_position p = {.kind = GOPC_FREECELL_CELL, .column = 5, .index = 7, .cell = 3, .suit = 2};
    CHECK(!freecell_get_position(NULL, 0, &p) && !freecell_get_position(&s, 0, NULL));
    CHECK(!freecell_get_position(&s, 52, &p) && !freecell_get_position(&s, 54, &p));
    CHECK(p.kind == GOPC_FREECELL_CELL && p.column == 5 && p.index == 7 && p.cell == 3 && p.suit == 2);
    uint8_t expected = 0;
    for (uint8_t col = 0; col < 8; ++col) {
        uint8_t height = col < 4 ? 7 : 6;
        CHECK(freecell_tableau_count(&s, col) == height);
        for (uint8_t i = 0; i < height; ++i) {
            CHECK(freecell_tableau_card_at(&s, col, i, &id) && id == expected++);
            CHECK(s.base.position[id] == 8 * i + col);
            CHECK(freecell_get_position(&s, id, &p) && p.kind == GOPC_FREECELL_TABLEAU);
            CHECK(p.column == col && p.index == i && p.cell == 0 && p.suit == 0);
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

    freecell_state original = s;
    CHECK(!freecell_deal(NULL, 52, s.base.rule, &s));
    CHECK(!freecell_deal(deck, 52, s.base.rule, NULL));
    CHECK(!freecell_deal(deck, 51, s.base.rule, &s));
    CHECK(!freecell_deal(deck, 52, 4, &s));
    deck[51] = 52;
    CHECK(!freecell_deal(deck, 52, s.base.rule, &s));
    deck[51] = 0;
    CHECK(!freecell_deal(deck, 52, s.base.rule, &s));
    CHECK(memcmp(&s, &original, sizeof s) == 0);
    return 0;
}
