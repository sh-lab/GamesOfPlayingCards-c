#include "check.h"
#include "gopc/card.h"
#include "gopc/freecell.h"
#include <string.h>

/* Fill five other columns, leaving column 7 empty and the chosen run in column 0. */
static gopc_state run_board(const uint8_t *run, uint8_t length, uint8_t cells)
{
    gopc_state s;
    s.rule = GOPC_RULE_FREECELL_STANDARD;
    memset(s.position, GOPC_POSITION_OUTSIDE, sizeof s.position);
    for (uint8_t i = 0; i < length; ++i)
        s.position[run[i]] = 8 * i;
    s.position[29] = 1; /* red eight */
    uint8_t filled = 0, others = 0;
    for (uint8_t id = 0; id < 52; ++id) {
        if (s.position[id] != GOPC_POSITION_OUTSIDE)
            continue;
        if (filled < cells)
            s.position[id] = 0xA0 + filled++;
        else {
            s.position[id] = 8 * (others / 5) + 2 + others % 5;
            ++others;
        }
    }
    return s;
}

static void check_runs(void)
{
    const uint8_t run[] = {24, 21, 16, 13, 8};
    for (uint8_t length = 2; length <= 5; ++length) {
        gopc_state s = run_board(run, length, 3);
        CHECK(freecell_can_move_to_tableau(&s, run[0], 1) == (length <= 4));
        CHECK(freecell_can_move_to_tableau(&s, run[0], 7) == (length <= 2));
        if (length == 4) {
            gopc_state next = freecell_do_move_to_tableau(&s, run[0], 1);
            CHECK(freecell_tableau_count(&next, 0) == 0);
            for (uint8_t i = 0; i < length; ++i)
                CHECK(next.position[run[i]] == 8 * (i + 1) + 1);
        }
    }
    const uint8_t same_color[] = {24, 20}, gap[] = {24, 17};
    gopc_state s = run_board(same_color, 2, 0);
    CHECK(!freecell_can_move_to_tableau(&s, 24, 7));
    s = run_board(gap, 2, 0);
    CHECK(!freecell_can_move_to_tableau(&s, 24, 7));
    const uint8_t same_color_in_middle[] = {24, 21, 17, 12}; /* black 7, red 6, red 5, black 4 */
    s = run_board(same_color_in_middle, 4, 0);
    CHECK(!freecell_can_move_to_tableau(&s, 24, 7));

    const uint8_t column[] = {1, 4, 9, 12, 17, 20, 48, 45, 40, 37, 32, 29, 24, 21, 16, 13, 8, 5, 0};
    uint8_t id;
    memset(s.position, 0xB0, 52); /* Clubs and diamonds are complete. */
    for (uint8_t i = 0; i < 19; ++i)
        s.position[column[i]] = 8 * i;
    const uint8_t remaining[] = {41, 28, 33, 36, 25, 44, 49};
    for (uint8_t i = 0; i < 7; ++i)
        s.position[remaining[i]] = i < 3 ? 1 + i : 0xA0 + i - 3;
    for (uint8_t i = 0; i < 19; ++i)
        CHECK(freecell_tableau_card_at(&s, 0, i, &id) && id == column[i]);
    CHECK(!freecell_can_move_to_tableau(&s, 48, 7));
    /* Put the black ten on the red jack, freeing a cell without consuming an empty column. */
    CHECK(freecell_can_move_to_tableau(&s, 36, 1));
    s = freecell_do_move_to_tableau(&s, 36, 1);
    CHECK(freecell_can_move_to_tableau(&s, 48, 7));
    gopc_state next = freecell_do_move_to_tableau(&s, 48, 7);
    CHECK(freecell_tableau_count(&next, 0) == 6);
    for (uint8_t i = 0; i < 13; ++i)
        CHECK(freecell_tableau_card_at(&next, 7, i, &id) && id == column[6 + i]);
}

int main(void)
{
    uint8_t deck[52], id;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    gopc_state s;
    CHECK(freecell_deal(deck, 52, GOPC_RULE_FREECELL_STANDARD, &s));
    gopc_state original = s;
    CHECK(!freecell_can_move_to_tableau(&s, 20, 2));
    CHECK(!freecell_can_move_to_tableau(&s, 20, 8));
    CHECK(!freecell_can_move_to_tableau(&s, GOPC_CARD_INVALID, 0));
    CHECK(!freecell_can_move_to_cell(&s, 52));
    CHECK(!freecell_can_move_to_cell(&s, 19));
    CHECK(!freecell_can_move_to_foundation(&s, 0));
    CHECK(freecell_can_move_to_tableau(&s, 20, 3));
    gopc_state next = freecell_do_move_to_tableau(&s, 20, 3);
    freecell_position p;
    CHECK(freecell_get_position(&next, 20, &p) && p.kind == GOPC_FREECELL_TABLEAU);
    CHECK(p.column == 3 && p.index == 7);
    CHECK(memcmp(&s, &original, sizeof s) == 0 && next.position[20] == 59);
    CHECK(freecell_tableau_card_at(&next, 2, 5, &id) && id == 19);

    for (uint8_t i = 0; i < 4; ++i) {
        CHECK(freecell_can_move_to_cell(&s, 6 - i));
        s = freecell_do_move_to_cell(&s, 6 - i);
        CHECK(freecell_cell_card(&s, i, &id) && id == 6 - i);
        CHECK(freecell_get_position(&s, id, &p) && p.kind == GOPC_FREECELL_CELL && p.cell == i);
        CHECK(p.column == 0 && p.index == 0 && p.suit == 0);
    }
    CHECK(!freecell_can_move_to_cell(&s, 2));
    CHECK(!freecell_can_move_to_foundation(&s, 6));
    CHECK(freecell_can_move_to_foundation(&s, 3));
    s = freecell_do_move_to_foundation(&s, 3);
    CHECK(!freecell_can_move_to_tableau(&s, 3, 1));
    CHECK(freecell_can_move_to_foundation(&s, 2));
    s = freecell_do_move_to_foundation(&s, 2);
    CHECK(freecell_can_move_to_foundation(&s, 6));
    s = freecell_do_move_to_foundation(&s, 6);
    CHECK(freecell_foundation_top(&s, 2, &id) && id == 6);
    CHECK(freecell_get_position(&s, 6, &p) && p.kind == GOPC_FREECELL_FOUNDATION);
    CHECK(p.suit == 2 && p.index == 1 && p.cell == 0 && p.column == 0);
    CHECK(freecell_get_position(&s, 2, &p) && p.kind == GOPC_FREECELL_FOUNDATION && p.index == 0);
    CHECK(freecell_can_move_to_cell(&s, 20));
    s = freecell_do_move_to_cell(&s, 20);
    CHECK(freecell_cell_card(&s, 0, &id) && id == 20);
    CHECK(freecell_can_move_to_tableau(&s, 20, 3));
    s = freecell_do_move_to_tableau(&s, 20, 3);
    CHECK(!freecell_cell_card(&s, 0, &id) && s.position[20] == 59);
    check_runs();
    return 0;
}
