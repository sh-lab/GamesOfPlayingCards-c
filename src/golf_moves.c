#include "gopc/golf_moves.h"

static void append(golf_move *out, size_t capacity, size_t *count, golf_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t golf_get_legal_moves(const golf_state *state,
                            golf_move *out_moves, size_t capacity)
{
    size_t count = 0;

    if (golf_can_draw(state))
        append(out_moves, capacity, &count,
               (golf_move){GOPC_GOLF_MOVE_DRAW, GOPC_CARD_INVALID});

    for (uint8_t id = 0; id <= GOPC_CARD_EXTRA_JOKER; ++id) {
        if (golf_can_move_to_hand(state, id))
            append(out_moves, capacity, &count,
                   (golf_move){GOPC_GOLF_MOVE_TO_HAND, id});
    }
    return count;
}

golf_state golf_do_move(const golf_state *state, golf_move move)
{
    switch (move.kind) {
    case GOPC_GOLF_MOVE_DRAW:
        return golf_do_draw(state);
    case GOPC_GOLF_MOVE_TO_HAND:
        return golf_do_move_to_hand(state, move.card_id);
    }
    return *state;
}
