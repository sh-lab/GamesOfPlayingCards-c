#include "gopc/yukon_moves.h"

static void append(yukon_move *out, size_t capacity, size_t *count, yukon_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t yukon_get_legal_moves(const yukon_state *state,
                             yukon_move *out_moves, size_t capacity)
{
    size_t count = 0;

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (yukon_can_open(state, id))
            append(out_moves, capacity, &count,
                   (yukon_move){GOPC_YUKON_MOVE_OPEN, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (yukon_can_move_to_foundation(state, id))
            append(out_moves, capacity, &count,
                   (yukon_move){GOPC_YUKON_MOVE_TO_FOUNDATION, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 7; ++col) {
            if (yukon_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (yukon_move){GOPC_YUKON_MOVE_TO_TABLEAU, id, col});
        }
    }
    return count;
}

yukon_state yukon_do_move(const yukon_state *state, yukon_move move)
{
    switch (move.kind) {
    case GOPC_YUKON_MOVE_OPEN:
        return yukon_do_open(state, move.card_id);
    case GOPC_YUKON_MOVE_TO_FOUNDATION:
        return yukon_do_move_to_foundation(state, move.card_id);
    case GOPC_YUKON_MOVE_TO_TABLEAU:
        return yukon_do_move_to_tableau(state, move.card_id, move.dest_column);
    }
    return *state;
}
