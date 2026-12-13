#include "gopc/shuffle.h"

static void shuffle(uint8_t *deck, uint8_t count, gopc_random_below random_below, void *ctx)
{
    for (uint8_t i = 0; i < count; ++i)
        deck[i] = i;
    while (count > 1) {
        uint32_t j = random_below(ctx, count);
        --count;
        uint8_t last = deck[count];
        deck[count] = deck[j];
        deck[j] = last;
    }
}

void gopc_shuffle_no_joker(uint8_t deck[52], gopc_random_below random_below, void *ctx)
{
    shuffle(deck, 52, random_below, ctx);
}

void gopc_shuffle_one_joker(uint8_t deck[53], gopc_random_below random_below, void *ctx)
{
    shuffle(deck, 53, random_below, ctx);
}

void gopc_shuffle_two_jokers(uint8_t deck[54], gopc_random_below random_below, void *ctx)
{
    shuffle(deck, 54, random_below, ctx);
}
