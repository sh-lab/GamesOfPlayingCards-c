#include "check.h"
#include "gopc/klondike_moves.h"
#include <string.h>

int main(void)
{
    /* Tips are sevens and nines; all aces, sixes and eights are hidden. */
    uint8_t deck[52] = {
        24, 0,25, 1,2,26, 3,20,21,27, 22,23,28,29,32,
        30,31,4,5,6,33, 7,8,9,10,11,12,34,
        13,14,15,16,17,18,19,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51
    };
    klondike_state s;
    for (uint8_t rule = 1; rule <= 4; ++rule) {
        CHECK(klondike_deal(deck, 52, rule, &s));
        klondike_state original = s;
        CHECK(!klondike_is_won(&s) && klondike_is_lost(&s));
        CHECK(memcmp(&s, &original, sizeof s) == 0);
        CHECK(klondike_can_draw(&s));
        klondike_move draw;
        CHECK(klondike_get_legal_moves(&s, &draw, 1) == 1);
        CHECK(draw.kind == GOPC_KLONDIKE_MOVE_DRAW &&
              draw.card_id == GOPC_CARD_INVALID && draw.dest_column == 0);
        while (klondike_can_draw(&s)) s = klondike_do_draw(&s);
        CHECK(klondike_is_lost(&s));
    }

    /* An ace is reachable on the first draw, but buried by the second. */
    deck[1] = deck[49];
    deck[49] = 0;
    for (uint8_t rule = 3; rule <= 4; ++rule) {
        CHECK(klondike_deal(deck, 52, rule, &s));
        CHECK(!klondike_is_lost(&s));
        s = klondike_do_draw(&s);
        CHECK(klondike_can_move_to_foundation(&s, 0));
        klondike_state moved = klondike_do_move_to_foundation(&s, 0);
        uint8_t id;
        CHECK(klondike_waste_top(&moved, &id) && id == 50);
        s = klondike_do_draw(&s);
        CHECK(klondike_is_lost(&s) == (rule == 3));
    }

    memset(s.base.position, 0x90, 52);
    CHECK(klondike_is_won(&s) && !klondike_is_lost(&s));
    klondike_move moves[28];
    CHECK(klondike_get_legal_moves(&s, moves, 28) == 28);
    for (size_t i = 0; i < 28; ++i) {
        CHECK(moves[i].kind == GOPC_KLONDIKE_MOVE_TO_TABLEAU &&
              moves[i].card_id == 48 + i / 7 && moves[i].dest_column == i % 7);
        klondike_state expected = klondike_do_move_to_tableau(&s, 48 + i / 7, i % 7);
        klondike_state actual = klondike_do_move(&s, moves[i]);
        CHECK(memcmp(&actual, &expected, sizeof actual) == 0);
    }
    CHECK(klondike_can_move_to_tableau(&s, 48, 0));
    klondike_state next = klondike_do_move_to_tableau(&s, 48, 0);
    CHECK(!klondike_is_won(&next) && !klondike_is_lost(&next));
    CHECK(klondike_can_move_to_foundation(&next, 48));
    next = klondike_do_move_to_foundation(&next, 48);
    CHECK(memcmp(&s, &next, sizeof s) == 0);
}
