#include "gopc/canfield_moves.h"

static void append(canfield_move *out, size_t capacity, size_t *count, canfield_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t canfield_get_legal_moves(const canfield_state *state,
                                canfield_move *out_moves, size_t capacity)
{
    size_t count = 0;

    if (canfield_can_draw(state))
        append(out_moves, capacity, &count,
               (canfield_move){GOPC_CANFIELD_MOVE_DRAW, GOPC_CARD_INVALID, 0});

    if (canfield_can_redeal(state))
        append(out_moves, capacity, &count,
               (canfield_move){GOPC_CANFIELD_MOVE_REDEAL, GOPC_CARD_INVALID, 0});

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (canfield_can_move_to_foundation(state, id))
            append(out_moves, capacity, &count,
                   (canfield_move){GOPC_CANFIELD_MOVE_TO_FOUNDATION, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 4; ++col) {
            if (canfield_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (canfield_move){GOPC_CANFIELD_MOVE_TO_TABLEAU, id, col});
        }
    }
    return count;
}

canfield_state canfield_do_move(const canfield_state *state, canfield_move move)
{
    switch (move.kind) {
    case GOPC_CANFIELD_MOVE_DRAW:
        return canfield_do_draw(state);
    case GOPC_CANFIELD_MOVE_REDEAL:
        return canfield_do_redeal(state);
    case GOPC_CANFIELD_MOVE_TO_FOUNDATION:
        return canfield_do_move_to_foundation(state, move.card_id);
    case GOPC_CANFIELD_MOVE_TO_TABLEAU:
        return canfield_do_move_to_tableau(state, move.card_id, move.dest_column);
    }
    return *state;
}
