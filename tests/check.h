#ifndef GOPC_TEST_CHECK_H
#define GOPC_TEST_CHECK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

/* Compare the entire next state and check the dispatcher left its input alone. */
#define CHECK_DISPATCH(game, state, expected, ...) do { \
    game##_state input = (state); \
    game##_state want = (expected); \
    game##_state got = game##_do_move(&input, __VA_ARGS__); \
    CHECK(memcmp(&got, &want, sizeof got) == 0); \
    CHECK(memcmp(&input, &(state), sizeof input) == 0); \
} while (0)

#endif
