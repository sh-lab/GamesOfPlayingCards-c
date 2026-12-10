#ifndef GOPC_SHUFFLE_H
#define GOPC_SHUFFLE_H

#include <stdint.h>

/* Return a uniform integer in [0, upper_bound). */
typedef uint32_t (*gopc_random_below)(void *rng_context, uint32_t upper_bound);

void gopc_shuffle_no_joker(uint8_t out_deck[52], gopc_random_below random_below, void *rng_context);
void gopc_shuffle_one_joker(uint8_t out_deck[53], gopc_random_below random_below, void *rng_context);
void gopc_shuffle_two_jokers(uint8_t out_deck[54], gopc_random_below random_below, void *rng_context);

#endif
