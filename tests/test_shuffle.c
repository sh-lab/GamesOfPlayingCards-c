#include "check.h"
#include "gopc/card.h"
#include "gopc/klondike.h"
#include "gopc/shuffle.h"

static uint32_t first(void *ctx, uint32_t bound)
{
    uint32_t *expected = ctx;
    CHECK(bound == *expected && bound > 1);
    --*expected;
    return 0;
}

static uint32_t last(void *ctx, uint32_t bound)
{
    (void)ctx;
    return bound - 1;
}

int main(void)
{
    void (*shuffle[])(uint8_t *, gopc_random_below, void *) = {
        gopc_shuffle_no_joker, gopc_shuffle_one_joker, gopc_shuffle_two_jokers
    };
    for (unsigned j = 0; j < 3; ++j) {
        unsigned n = 52 + j;
        uint8_t deck[55] = {0};
        deck[n] = UINT8_MAX;
        uint32_t expected = n;
        shuffle[j](deck, first, &expected);
        CHECK(expected == 1 && deck[n] == UINT8_MAX);
        for (unsigned i = 0; i < n; ++i)
            CHECK(deck[i] == (i + 1) % n);
        if (j == 0) {
            klondike_state s;
            CHECK(klondike_deal(deck, n, GOPC_RULE_KLONDIKE_DRAW1_NO_REDEAL, &s));
            CHECK(klondike_can_draw(&s));
            klondike_state next = klondike_do_draw(&s);
            uint8_t id;
            CHECK(klondike_waste_top(&next, &id) && id == GOPC_CARD_SPADE_A);
            CHECK(klondike_can_move_to_foundation(&next, id));
        }

        shuffle[j](deck, last, NULL);
        for (unsigned i = 0; i < n; ++i)
            CHECK(deck[i] == i);
    }
}
