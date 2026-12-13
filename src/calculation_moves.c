#include "gopc/calculation_moves.h"

static void append(calculation_move *out, size_t capacity, size_t *count, calculation_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t calculation_get_legal_moves(const calculation_state *state,
                                   calculation_move *out_moves, size_t capacity)
{
    size_t count = 0;

    if (calculation_can_draw(state))
        append(out_moves, capacity, &count,
               (calculation_move){GOPC_CALCULATION_MOVE_DRAW, GOPC_CARD_INVALID, 0});

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 4; ++col) {
            if (calculation_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (calculation_move){GOPC_CALCULATION_MOVE_TO_TABLEAU, id, col});
        }
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 4; ++col) {
            if (calculation_can_move_to_foundation(state, id, col))
                append(out_moves, capacity, &count,
                       (calculation_move){GOPC_CALCULATION_MOVE_TO_FOUNDATION, id, col});
        }
    }
    return count;
}

calculation_state calculation_do_move(const calculation_state *state, calculation_move move)
{
    switch (move.kind) {
    case GOPC_CALCULATION_MOVE_DRAW:
        return calculation_do_draw(state);
    case GOPC_CALCULATION_MOVE_TO_TABLEAU:
        return calculation_do_move_to_tableau(state, move.card_id, move.dest_column);
    case GOPC_CALCULATION_MOVE_TO_FOUNDATION:
        return calculation_do_move_to_foundation(state, move.card_id, move.dest_column);
    }
    return *state;
}
