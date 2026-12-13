#include "gopc/klondike_moves.h"

static void append(klondike_move *out, size_t capacity, size_t *count, klondike_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t klondike_get_legal_moves(const klondike_state *state,
                                klondike_move *out_moves, size_t capacity)
{
    size_t count = 0;

    if (klondike_can_draw(state))
        append(out_moves, capacity, &count,
               (klondike_move){GOPC_KLONDIKE_MOVE_DRAW, GOPC_CARD_INVALID, 0});

    if (klondike_can_redeal(state))
        append(out_moves, capacity, &count,
               (klondike_move){GOPC_KLONDIKE_MOVE_REDEAL, GOPC_CARD_INVALID, 0});

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (klondike_can_move_to_foundation(state, id))
            append(out_moves, capacity, &count,
                   (klondike_move){GOPC_KLONDIKE_MOVE_TO_FOUNDATION, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 7; ++col) {
            if (klondike_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (klondike_move){GOPC_KLONDIKE_MOVE_TO_TABLEAU, id, col});
        }
    }
    return count;
}

klondike_state klondike_do_move(const klondike_state *state, klondike_move move)
{
    switch (move.kind) {
    case GOPC_KLONDIKE_MOVE_DRAW:
        return klondike_do_draw(state);
    case GOPC_KLONDIKE_MOVE_REDEAL:
        return klondike_do_redeal(state);
    case GOPC_KLONDIKE_MOVE_TO_FOUNDATION:
        return klondike_do_move_to_foundation(state, move.card_id);
    case GOPC_KLONDIKE_MOVE_TO_TABLEAU:
        return klondike_do_move_to_tableau(state, move.card_id, move.dest_column);
    }
    return *state;
}
