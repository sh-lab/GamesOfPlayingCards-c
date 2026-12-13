#include "gopc/four_leaf_clover_moves.h"
#include <string.h>

struct enumeration {
    const four_leaf_clover_state *state;
    four_leaf_clover_move *out;
    size_t capacity, total;
    bool field[GOPC_CARD_JOKER];
};

static void combinations(struct enumeration *e, four_leaf_clover_move *move, uint8_t depth)
{
    if (depth == move->count) {
        if (four_leaf_clover_can_remove(e->state, move->card_ids, depth)) {
            if (e->out && e->total < e->capacity)
                e->out[e->total] = *move;
            ++e->total;
        }
        return;
    }

    /* The first card chooses the suit. Higher IDs in that suit are four apart. */
    uint8_t first = depth ? move->card_ids[depth - 1] + GOPC_SUIT_COUNT : 0;
    uint8_t step = depth ? GOPC_SUIT_COUNT : 1;
    for (uint8_t id = first; id < GOPC_CARD_JOKER; id += step) {
        if (!e->field[id])
            continue;
        move->card_ids[depth] = id;
        combinations(e, move, depth + 1);
    }
}

size_t four_leaf_clover_get_legal_moves(const four_leaf_clover_state *s, four_leaf_clover_move *out, size_t capacity)
{
    struct enumeration e = {.state = s, .out = out, .capacity = capacity};
    for (uint8_t id = 0; id < GOPC_CARD_JOKER; ++id) {
        four_leaf_clover_position pos;
        e.field[id] = four_leaf_clover_get_position(s, id, &pos) && pos.kind == GOPC_FOUR_LEAF_CLOVER_FIELD;
    }
    four_leaf_clover_move move = {.kind = GOPC_FOUR_LEAF_CLOVER_MOVE_REMOVE};
    memset(move.card_ids, GOPC_CARD_INVALID, sizeof move.card_ids);
    for (move.count = 2; move.count <= 5; ++move.count)
        combinations(&e, &move, 0);
    return e.total;
}

four_leaf_clover_state four_leaf_clover_do_move(const four_leaf_clover_state *s, four_leaf_clover_move move)
{
    return four_leaf_clover_do_remove(s, move.card_ids, move.count);
}
