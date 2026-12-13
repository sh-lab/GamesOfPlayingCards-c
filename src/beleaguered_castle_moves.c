#include "gopc/beleaguered_castle_moves.h"

static void append(beleaguered_castle_move *out, size_t capacity, size_t *count, beleaguered_castle_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t beleaguered_castle_get_legal_moves(const beleaguered_castle_state *state,
                                          beleaguered_castle_move *out_moves, size_t capacity)
{
    size_t count = 0;

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (beleaguered_castle_can_move_to_foundation(state, id))
            append(out_moves, capacity, &count,
                   (beleaguered_castle_move){GOPC_BELEAGUERED_CASTLE_MOVE_TO_FOUNDATION, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 8; ++col) {
            if (beleaguered_castle_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (beleaguered_castle_move){GOPC_BELEAGUERED_CASTLE_MOVE_TO_TABLEAU, id, col});
        }
    }
    return count;
}

beleaguered_castle_state beleaguered_castle_do_move(const beleaguered_castle_state *state, beleaguered_castle_move move)
{
    switch (move.kind) {
    case GOPC_BELEAGUERED_CASTLE_MOVE_TO_FOUNDATION:
        return beleaguered_castle_do_move_to_foundation(state, move.card_id);
    case GOPC_BELEAGUERED_CASTLE_MOVE_TO_TABLEAU:
        return beleaguered_castle_do_move_to_tableau(state, move.card_id, move.dest_column);
    }
    return *state;
}
