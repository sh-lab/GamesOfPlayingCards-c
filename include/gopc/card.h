#ifndef GOPC_CARD_H
#define GOPC_CARD_H

#include <stdint.h>

#define GOPC_COLOR_BLACK 0
#define GOPC_COLOR_RED 1

#define GOPC_SUIT_SPADE 0
#define GOPC_SUIT_HEART 1
#define GOPC_SUIT_CLUB 2
#define GOPC_SUIT_DIAMOND 3
#define GOPC_SUIT_COUNT 4

#define GOPC_RANK_A 1
#define GOPC_RANK_2 2
#define GOPC_RANK_3 3
#define GOPC_RANK_4 4
#define GOPC_RANK_5 5
#define GOPC_RANK_6 6
#define GOPC_RANK_7 7
#define GOPC_RANK_8 8
#define GOPC_RANK_9 9
#define GOPC_RANK_10 10
#define GOPC_RANK_J 11
#define GOPC_RANK_Q 12
#define GOPC_RANK_K 13

#define GOPC_CARD_SPADE_A 0
#define GOPC_CARD_HEART_A 1
#define GOPC_CARD_CLUB_A 2
#define GOPC_CARD_DIAMOND_A 3
#define GOPC_CARD_SPADE_2 4
#define GOPC_CARD_HEART_2 5
#define GOPC_CARD_CLUB_2 6
#define GOPC_CARD_DIAMOND_2 7
#define GOPC_CARD_SPADE_3 8
#define GOPC_CARD_HEART_3 9
#define GOPC_CARD_CLUB_3 10
#define GOPC_CARD_DIAMOND_3 11
#define GOPC_CARD_SPADE_4 12
#define GOPC_CARD_HEART_4 13
#define GOPC_CARD_CLUB_4 14
#define GOPC_CARD_DIAMOND_4 15
#define GOPC_CARD_SPADE_5 16
#define GOPC_CARD_HEART_5 17
#define GOPC_CARD_CLUB_5 18
#define GOPC_CARD_DIAMOND_5 19
#define GOPC_CARD_SPADE_6 20
#define GOPC_CARD_HEART_6 21
#define GOPC_CARD_CLUB_6 22
#define GOPC_CARD_DIAMOND_6 23
#define GOPC_CARD_SPADE_7 24
#define GOPC_CARD_HEART_7 25
#define GOPC_CARD_CLUB_7 26
#define GOPC_CARD_DIAMOND_7 27
#define GOPC_CARD_SPADE_8 28
#define GOPC_CARD_HEART_8 29
#define GOPC_CARD_CLUB_8 30
#define GOPC_CARD_DIAMOND_8 31
#define GOPC_CARD_SPADE_9 32
#define GOPC_CARD_HEART_9 33
#define GOPC_CARD_CLUB_9 34
#define GOPC_CARD_DIAMOND_9 35
#define GOPC_CARD_SPADE_10 36
#define GOPC_CARD_HEART_10 37
#define GOPC_CARD_CLUB_10 38
#define GOPC_CARD_DIAMOND_10 39
#define GOPC_CARD_SPADE_J 40
#define GOPC_CARD_HEART_J 41
#define GOPC_CARD_CLUB_J 42
#define GOPC_CARD_DIAMOND_J 43
#define GOPC_CARD_SPADE_Q 44
#define GOPC_CARD_HEART_Q 45
#define GOPC_CARD_CLUB_Q 46
#define GOPC_CARD_DIAMOND_Q 47
#define GOPC_CARD_SPADE_K 48
#define GOPC_CARD_HEART_K 49
#define GOPC_CARD_CLUB_K 50
#define GOPC_CARD_DIAMOND_K 51
#define GOPC_CARD_JOKER 52
#define GOPC_CARD_EXTRA_JOKER 53

/* No card ID. Never use this value as an index into position[]. */
#define GOPC_CARD_INVALID 0xFF

/* Standard cards only (IDs 0-51): black = 0, red = 1. */
static inline uint8_t gopc_card_color(uint8_t id)
{
    return id & 1u;
}

/* Spades = 0, hearts = 1, clubs = 2, diamonds = 3. */
static inline uint8_t gopc_card_suit(uint8_t id)
{
    return id & 3u;
}

/* Ace = 1 through king = 13. */
static inline uint8_t gopc_card_rank(uint8_t id)
{
    return (id >> 2) + 1u;
}

#endif
