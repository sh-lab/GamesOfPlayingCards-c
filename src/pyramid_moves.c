#include "gopc/pyramid_moves.h"

static void emit(pyramid_move *out, size_t capacity, size_t *total,
                 pyramid_move_kind kind, uint8_t first, uint8_t second)
{
    if (out && *total < capacity)
        out[*total] = (pyramid_move){kind, first, second};
    ++*total;
}

size_t pyramid_get_legal_moves(const pyramid_state *s, pyramid_move *out, size_t capacity)
{
    size_t total = 0;
    if (pyramid_can_draw(s))
        emit(out, capacity, &total, GOPC_PYRAMID_MOVE_DRAW, GOPC_CARD_INVALID, GOPC_CARD_INVALID);
    else if (pyramid_can_redeal(s))
        emit(out, capacity, &total, GOPC_PYRAMID_MOVE_REDEAL, GOPC_CARD_INVALID, GOPC_CARD_INVALID);

    uint8_t selectable[GOPC_CARD_EXTRA_JOKER + 1], count = 0;
    for (uint8_t id = 0; id <= GOPC_CARD_EXTRA_JOKER; ++id) {
        if (!pyramid_can_select_for_remove(s, id))
            continue;
        selectable[count++] = id;
        if (pyramid_can_remove_king(s, id))
            emit(out, capacity, &total, GOPC_PYRAMID_MOVE_REMOVE_KING, id, GOPC_CARD_INVALID);
    }
    for (uint8_t i = 0; i < count; ++i)
        for (uint8_t j = i + 1; j < count; ++j)
            if (pyramid_can_remove_pair(s, selectable[i], selectable[j]))
                emit(out, capacity, &total, GOPC_PYRAMID_MOVE_REMOVE_PAIR, selectable[i], selectable[j]);
    return total;
}

pyramid_state pyramid_do_move(const pyramid_state *s, pyramid_move move)
{
    switch (move.kind) {
    case GOPC_PYRAMID_MOVE_DRAW: return pyramid_do_draw(s);
    case GOPC_PYRAMID_MOVE_REDEAL: return pyramid_do_redeal(s);
    case GOPC_PYRAMID_MOVE_REMOVE_KING: return pyramid_do_remove_king(s, move.first_id);
    case GOPC_PYRAMID_MOVE_REMOVE_PAIR: return pyramid_do_remove_pair(s, move.first_id, move.second_id);
    }
    return *s;
}
