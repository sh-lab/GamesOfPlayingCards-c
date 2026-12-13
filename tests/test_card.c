#include "check.h"
#include "gopc/card.h"
#include "gopc/state.h"

_Static_assert(GOPC_CARD_INVALID == 0xFF, "unexpected invalid card ID");
_Static_assert(GOPC_POSITION_OUTSIDE == 0xFF, "unexpected outside position");

int main(void)
{
    const uint8_t colors[] = {GOPC_COLOR_BLACK, GOPC_COLOR_RED, GOPC_COLOR_BLACK, GOPC_COLOR_RED};
    const uint8_t suits[] = {GOPC_SUIT_SPADE, GOPC_SUIT_HEART, GOPC_SUIT_CLUB, GOPC_SUIT_DIAMOND};
    const uint8_t ranks[] = {
        GOPC_RANK_A, GOPC_RANK_2, GOPC_RANK_3, GOPC_RANK_4, GOPC_RANK_5, GOPC_RANK_6,
        GOPC_RANK_7, GOPC_RANK_8, GOPC_RANK_9, GOPC_RANK_10, GOPC_RANK_J, GOPC_RANK_Q, GOPC_RANK_K
    };
    uint8_t id = GOPC_CARD_SPADE_A;
    for (size_t r = 0; r < sizeof ranks / sizeof ranks[0]; ++r) {
        for (size_t s = 0; s < GOPC_SUIT_COUNT; ++s, ++id) {
            CHECK(gopc_card_color(id) == colors[s]);
            CHECK(gopc_card_suit(id) == suits[s]);
            CHECK(gopc_card_rank(id) == ranks[r]);
        }
    }
}
