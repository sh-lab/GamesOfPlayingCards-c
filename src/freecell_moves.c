#include "gopc/freecell_moves.h"

static void append(freecell_move *out, size_t capacity, size_t *count, freecell_move move)
{
    if (out && *count < capacity)
        out[*count] = move;
    ++*count;
}

size_t freecell_get_legal_moves(const freecell_state *state,
                                freecell_move *out_moves, size_t capacity)
{
    size_t count = 0;

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (freecell_can_move_to_cell(state, id))
            append(out_moves, capacity, &count,
                   (freecell_move){GOPC_FREECELL_MOVE_TO_CELL, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        if (freecell_can_move_to_foundation(state, id))
            append(out_moves, capacity, &count,
                   (freecell_move){GOPC_FREECELL_MOVE_TO_FOUNDATION, id, 0});
    }

    for (uint8_t id = 0; id <= GOPC_CARD_DIAMOND_K; ++id) {
        for (uint8_t col = 0; col < 8; ++col) {
            if (freecell_can_move_to_tableau(state, id, col))
                append(out_moves, capacity, &count,
                       (freecell_move){GOPC_FREECELL_MOVE_TO_TABLEAU, id, col});
        }
    }
    return count;
}

freecell_state freecell_do_move(const freecell_state *state, freecell_move move)
{
    switch (move.kind) {
    case GOPC_FREECELL_MOVE_TO_CELL:
        return freecell_do_move_to_cell(state, move.card_id);
    case GOPC_FREECELL_MOVE_TO_FOUNDATION:
        return freecell_do_move_to_foundation(state, move.card_id);
    case GOPC_FREECELL_MOVE_TO_TABLEAU:
        return freecell_do_move_to_tableau(state, move.card_id, move.dest_column);
    }
    return *state;
}
