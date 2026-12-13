#include "check.h"
#include "gopc/yukon_moves.h"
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
    uint8_t deck[52], id = 0;
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;
    yukon_state s;
    CHECK(yukon_deal(deck, 52, GOPC_RULE_YUKON_STANDARD, &s));
    CHECK(s.base.rule == GOPC_RULE_YUKON_STANDARD);
    CHECK(s.base.position[52] == GOPC_POSITION_OUTSIDE && s.base.position[53] == GOPC_POSITION_OUTSIDE);
    uint8_t n = 0;
    bool up = false;
    yukon_position p = {.kind = GOPC_YUKON_FOUNDATION, .column = 4, .index = 7, .suit = 1, .face_up = true};
    CHECK(!yukon_get_position(NULL, 0, &p) && !yukon_get_position(&s, 0, NULL));
    CHECK(!yukon_get_position(&s, 53, &p) && !yukon_get_position(&s, 54, &p));
    CHECK(p.kind == GOPC_YUKON_FOUNDATION && p.column == 4 && p.index == 7 && p.suit == 1 && p.face_up);
    for (uint8_t col = 0; col < 7; ++col) {
        uint8_t height = col == 0 ? 1 : col + 5;
        CHECK(yukon_tableau_count(&s, col) == height);
        for (uint8_t d = 0; d < height; ++d, ++n) {
            CHECK(yukon_tableau_card_at(&s, col, d, &id, &up) && id == n && up == (d >= col));
            CHECK(s.base.position[id] == (d ? n - 1 : 0x40 + col) + (up ? 0 : 0x80));
            CHECK(yukon_get_position(&s, id, &p) && p.kind == GOPC_YUKON_TABLEAU);
            CHECK(p.column == col && p.index == d && p.face_up == up && p.suit == 0);
        }
        CHECK(!yukon_tableau_card_at(&s, col, height, &id, &up));
    }
    CHECK(!yukon_tableau_card_at(&s, 0, 0, &id, NULL) && id == 51);
    CHECK(!yukon_tableau_card_at(&s, 1, 0, NULL, &up) && up);
    CHECK(!yukon_tableau_card_at(&s, 7, 0, &id, &up) && yukon_tableau_count(&s, 7) == 0);
    CHECK(!yukon_foundation_top(&s, 0, &id) && id == 51);
    CHECK(yukon_is_safe_to_move_to_foundation(&s, 0));
    CHECK(!yukon_can_move_to_foundation(&s, 1) && !yukon_can_open(&s, 1));
    CHECK(!yukon_can_open(&s, 52) && !yukon_can_move_to_tableau(&s, 53, 0));
    yukon_state original = s;
    CHECK(!yukon_deal(deck, 51, s.base.rule, &s) && !yukon_deal(deck, 52, 0, &s));
    CHECK(!yukon_deal(NULL, 52, s.base.rule, &s) && !yukon_deal(deck, 52, s.base.rule, NULL));
    deck[51] = 52;
    CHECK(!yukon_deal(deck, 52, s.base.rule, &s));
    deck[51] = 1;
    CHECK(!yukon_deal(deck, 52, s.base.rule, &s) && memcmp(&s, &original, sizeof s) == 0);
    deck[51] = 51;

    place(deck, 2, 24);  /* Spade seven heads an unordered five-card suffix. */
    place(deck, 0, 29);
    place(deck, 13, 28);
    CHECK(yukon_deal(deck, 52, s.base.rule, &s));
    CHECK(yukon_can_move_to_tableau(&s, 24, 0) && !yukon_can_move_to_tableau(&s, 24, 2));
    CHECK(!yukon_can_move_to_tableau(&s, 24, 1) && !yukon_can_move_to_tableau(&s, 24, 7));
    yukon_state next = yukon_do_move_to_tableau(&s, 24, 0);
    CHECK_DISPATCH(yukon, s, next, (yukon_move){GOPC_YUKON_MOVE_TO_TABLEAU, 24, 0});
    CHECK(yukon_tableau_count(&s, 1) == 6 && yukon_tableau_count(&next, 1) == 1);
    for (uint8_t i = 0; i < 5; ++i) {
        CHECK(yukon_tableau_card_at(&next, 0, i + 1, &id, &up) && id == deck[i + 2] && up);
        CHECK(yukon_get_position(&next, id, &p) && p.kind == GOPC_YUKON_TABLEAU);
        CHECK(p.column == 0 && p.index == i + 1 && p.face_up);
    }
    CHECK(next.base.position[1] == 0xC1 && !yukon_can_move_to_foundation(&next, 1));
    CHECK(yukon_can_open(&next, 1));
    CHECK_DISPATCH(yukon, next, yukon_do_open(&next, 1), (yukon_move){GOPC_YUKON_MOVE_OPEN, 1, 0});
    next = yukon_do_open(&next, 1);
    CHECK(yukon_get_position(&next, 1, &p) && p.face_up && p.column == 1 && p.index == 0);
    CHECK(next.base.position[1] == 0x41 && !yukon_can_open(&next, 1));
    CHECK(yukon_can_move_to_foundation(&next, 1));
    next = yukon_do_move_to_foundation(&next, 1);
    CHECK(yukon_get_position(&next, 1, &p) && p.kind == GOPC_YUKON_FOUNDATION);
    CHECK(p.suit == 1 && p.index == 0 && !p.face_up && p.column == 0);
    CHECK(yukon_foundation_top(&next, 1, &id) && id == 1);
    CHECK(!yukon_can_move_to_tableau(&next, 24, 1) && yukon_can_move_to_tableau(&next, 51, 1));
    CHECK(!yukon_can_move_to_tableau(&next, 1, 1));

    memset(s.base.position, 0x50, 52);
    s.base.position[49] = 0x40;
    s.base.position[50] = 0x41;
    s.base.position[46] = 50;
    CHECK(yukon_can_move_to_foundation(&s, 49) && !yukon_is_safe_to_move_to_foundation(&s, 49));
    yukon_move prefix[2];
    CHECK(yukon_get_legal_moves(&s, prefix, 2) > 2);
    CHECK(prefix[0].kind == GOPC_YUKON_MOVE_TO_FOUNDATION && prefix[0].card_id == 46);
    CHECK(prefix[1].kind == GOPC_YUKON_MOVE_TO_FOUNDATION && prefix[1].card_id == 49);
    CHECK_DISPATCH(yukon, s, yukon_do_move_to_foundation(&s, 49), prefix[1]);
    CHECK(yukon_can_move_to_foundation(&s, 46));
    s = yukon_do_move_to_foundation(&s, 46);
    CHECK(yukon_is_safe_to_move_to_foundation(&s, 49));
    s = yukon_do_move_to_foundation(&s, 49);
    CHECK(yukon_can_move_to_foundation(&s, 50));
    s = yukon_do_move_to_foundation(&s, 50);
    CHECK(yukon_is_won(&s) && !yukon_is_lost(&s));
    CHECK(yukon_get_position(&s, 46, &p) && p.kind == GOPC_YUKON_FOUNDATION && p.index == 11 && p.suit == 2);

    s.base.position[40] = 0xC3;
    s.base.position[48] = 0x80 + 40;
    s.base.position[44] = 48;
    CHECK(!yukon_is_won(&s) && yukon_is_lost(&s));
    s.base.position[44] |= 0x80;
    CHECK(!yukon_is_lost(&s) && yukon_can_open(&s, 44));
    return 0;
}
