#include "check.h"
#include "gopc/card.h"
#include "gopc/simple_simon_moves.h"
#include <string.h>

static void place(uint8_t *deck, uint8_t at, uint8_t id)
{
    uint8_t i = 0;
    while (deck[i] != id)
        ++i;
    deck[i] = deck[at];
    deck[at] = id;
}

int main(void)
{
    const uint8_t heights[] = {8, 8, 8, 7, 6, 5, 4, 3, 2, 1};
    uint8_t deck[52], id = GOPC_CARD_INVALID;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    simple_simon_state s;
    CHECK(simple_simon_deal(deck, 52, GOPC_RULE_SIMPLE_SIMON_STANDARD, &s));
    CHECK(s.base.rule == GOPC_RULE_SIMPLE_SIMON_STANDARD);
    CHECK(s.base.position[52] == GOPC_POSITION_OUTSIDE && s.base.position[53] == GOPC_POSITION_OUTSIDE);
    uint8_t n = 0;
    simple_simon_position p = {.kind = GOPC_SIMPLE_SIMON_FOUNDATION, .column = 3, .index = 7, .suit = 1};
    CHECK(!simple_simon_get_position(NULL, 0, &p) && !simple_simon_get_position(&s, 0, NULL));
    CHECK(!simple_simon_get_position(&s, 52, &p) && !simple_simon_get_position(&s, 54, &p));
    CHECK(p.kind == GOPC_SIMPLE_SIMON_FOUNDATION && p.column == 3 && p.index == 7 && p.suit == 1);
    for (uint8_t col = 0; col < 10; ++col) {
        CHECK(simple_simon_tableau_count(&s, col) == heights[col]);
        for (uint8_t d = 0; d < heights[col]; ++d) {
            CHECK(simple_simon_tableau_card_at(&s, col, d, &id) && id == n++);
            CHECK(s.base.position[id] == 10 * d + col);
            CHECK(simple_simon_get_position(&s, id, &p) && p.kind == GOPC_SIMPLE_SIMON_TABLEAU);
            CHECK(p.column == col && p.index == d && p.suit == 0);
        }
        CHECK(!simple_simon_tableau_card_at(&s, col, heights[col], &id));
    }
    CHECK(!simple_simon_tableau_card_at(&s, 0, 26, &id) && id == 51);
    CHECK(!simple_simon_tableau_card_at(&s, 10, 0, &id) && simple_simon_tableau_count(&s, 10) == 0);
    CHECK(!simple_simon_tableau_card_at(&s, 0, 0, NULL) && !simple_simon_is_suit_complete(&s, 4));
    simple_simon_state original = s;
    CHECK(!simple_simon_deal(NULL, 52, s.base.rule, &s) && !simple_simon_deal(deck, 52, s.base.rule, NULL));
    CHECK(!simple_simon_deal(deck, 53, s.base.rule, &s) && !simple_simon_deal(deck, 52, 0, &s));
    deck[51] = 52;
    CHECK(!simple_simon_deal(deck, 52, s.base.rule, &s));
    deck[51] = 2;
    CHECK(!simple_simon_deal(deck, 52, s.base.rule, &s) && memcmp(&s, &original, sizeof s) == 0);
    deck[51] = 51;

    place(deck, 5, 24);
    place(deck, 6, 20);
    place(deck, 7, 16);  /* Three spades, seven-six-five. No free columns. */
    place(deck, 15, 29);
    CHECK(simple_simon_deal(deck, 52, s.base.rule, &s));
    CHECK(simple_simon_can_move_to_tableau(&s, 24, 1));
    CHECK(!simple_simon_can_move_to_tableau(&s, 24, 0) && !simple_simon_can_move_to_tableau(&s, 24, 10));
    CHECK(!simple_simon_can_move_to_tableau(&s, 52, 0) && !simple_simon_can_move_to_foundation(&s, 52));
    simple_simon_state next = simple_simon_do_move_to_tableau(&s, 24, 1);
    CHECK_DISPATCH(simple_simon, s, next, (simple_simon_move){GOPC_SIMPLE_SIMON_MOVE_TO_TABLEAU, 24, 1});
    CHECK(simple_simon_tableau_count(&s, 0) == 8 && simple_simon_tableau_count(&next, 0) == 5);
    CHECK(next.base.position[24] == 81 && next.base.position[20] == 91 && next.base.position[16] == 101);
    CHECK(simple_simon_get_position(&next, 16, &p) && p.kind == GOPC_SIMPLE_SIMON_TABLEAU);
    CHECK(p.column == 1 && p.index == 10);
    place(deck, 6, 21);
    CHECK(simple_simon_deal(deck, 52, s.base.rule, &s) && !simple_simon_can_move_to_tableau(&s, 24, 1));
    place(deck, 6, 12);
    CHECK(simple_simon_deal(deck, 52, s.base.rule, &s) && !simple_simon_can_move_to_tableau(&s, 24, 1));

    /* Spades form a full run starting at depth seven; hearts remain on the tableau. */
    memset(s.base.position, 0xD0, 52);
    for (uint8_t rank = 0; rank < 13; ++rank) {
        s.base.position[rank * 4] = (19 - rank) * 10;
        s.base.position[rank * 4 + 1] = rank < 7 ? rank * 10 : (rank - 7) * 10 + 1;
    }
    CHECK(simple_simon_tableau_count(&s, 0) == 20 && simple_simon_tableau_card_at(&s, 0, 19, &id) && id == 0);
    CHECK(simple_simon_can_move_to_foundation(&s, 48) && !simple_simon_can_move_to_foundation(&s, 44));
    CHECK(simple_simon_can_move_to_tableau(&s, 20, 2) && !simple_simon_can_move_to_foundation(&s, 49));
    next = simple_simon_do_move_to_tableau(&s, 20, 2);
    CHECK(next.base.position[0] == 52 && !simple_simon_can_move_to_foundation(&next, 48));
    simple_simon_move first;
    CHECK(simple_simon_get_legal_moves(&s, &first, 1) > 1);
    CHECK(first.kind == GOPC_SIMPLE_SIMON_MOVE_TO_FOUNDATION && first.card_id == 48);
    next = simple_simon_do_move(&s, first);
    CHECK(simple_simon_is_suit_complete(&next, 0) && !simple_simon_is_suit_complete(&next, 1));
    CHECK(!simple_simon_can_move_to_tableau(&next, 48, 2) && !simple_simon_can_move_to_foundation(&next, 48));
    CHECK(simple_simon_tableau_count(&next, 0) == 7 && !simple_simon_is_lost(&next));
    for (uint8_t i = 0; i < 7; ++i)
        CHECK(simple_simon_tableau_card_at(&next, 0, i, &id) && id == 4 * i + 1);
    for (uint8_t i = 0; i < 13; ++i)
        next.base.position[4 * i + 1] = (12 - i) * 10 + 1;
    CHECK(!simple_simon_is_won(&next) && simple_simon_can_move_to_foundation(&next, 49));
    next = simple_simon_do_move_to_foundation(&next, 49);
    for (uint8_t i = 0; i < 13; ++i) {
        CHECK(simple_simon_get_position(&next, 49 - 4 * i, &p) && p.kind == GOPC_SIMPLE_SIMON_FOUNDATION);
        CHECK(p.index == i && p.suit == 1 && p.column == 0);
    }
    CHECK(simple_simon_is_won(&next) && !simple_simon_is_lost(&next));

    /* Tips A,3,5,7,9 of each suit. Opposite suits beneath prevent moving bundles. */
    uint8_t height[10] = {0};
    for (uint8_t suit = 0; suit < 2; ++suit) {
        uint8_t k = 0;
        for (uint8_t rank = 0; rank < 13; ++rank) {
            if (rank < 10 && rank % 2 == 0)
                continue;
            uint8_t col = (1 - suit) * 5 + k++ % 5;
            next.base.position[rank * 4 + suit] = height[col]++ * 10 + col;
        }
    }
    for (uint8_t col = 0; col < 10; ++col)
        next.base.position[(col % 5) * 8 + col / 5] = height[col] * 10 + col;
    CHECK(!simple_simon_is_won(&next) && simple_simon_is_lost(&next));
    return 0;
}
