#include "gopc/simple_simon_moves.h"

static void append(simple_simon_move *out, size_t capacity, size_t *count, simple_simon_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t simple_simon_get_legal_moves(const simple_simon_state *state,
                                    simple_simon_move *out_moves, size_t capacity)
{
    size_t count = 0;

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (simple_simon_can_move_to_foundation(state, id))
            append(out_moves, capacity, &count,
                   (simple_simon_move){GOPC_SIMPLE_SIMON_MOVE_TO_FOUNDATION, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 10; ++col) {
            if (simple_simon_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (simple_simon_move){GOPC_SIMPLE_SIMON_MOVE_TO_TABLEAU, id, col});
        }
    }
    return count;
}

simple_simon_state simple_simon_do_move(const simple_simon_state *state, simple_simon_move move)
{
    switch (move.kind) {
    case GOPC_SIMPLE_SIMON_MOVE_TO_FOUNDATION:
        return simple_simon_do_move_to_foundation(state, move.card_id);
    case GOPC_SIMPLE_SIMON_MOVE_TO_TABLEAU:
        return simple_simon_do_move_to_tableau(state, move.card_id, move.dest_column);
    }
    return *state;
}
