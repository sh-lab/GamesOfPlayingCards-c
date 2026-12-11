# アーキテクチャ

## 採用するC規格

公開APIとライブラリの実装には C11（ISO/IEC 9899:2011）を採用する。

## 公開ヘッダー

| インクルード名 | 公開する型・定数・関数 |
| --- | --- |
| `gopc/card.h` | 全54枚の[カードID定数](#カードidの公開定数) |
| `gopc/state.h` | ゲーム共通の局面型 `gopc_state` |
| `gopc/shuffle.h` | 乱数関数型 `gopc_random_below` と、ジョーカーの枚数別のシャッフル関数 |
| `gopc/klondike.h` | クロンダイクの[ルールID](klondike.md#ルールid)、配札、局面の参照、合法手の判定と適用、勝敗判定の関数 |
| `gopc/freecell.h` | フリーセルのルールID、配札、局面の参照、合法手の判定と適用、勝敗判定の関数 |

`gopc/klondike.h` と `gopc/freecell.h` は、関数の引数と戻り値に使う `gopc_state` の定義を `gopc/state.h` から読み込む。

## 局面の基本構造

局面は55バイトの構造体 `gopc_state` として公開する。

```c
#include <stdint.h>

typedef struct gopc_state {
    uint8_t position[54];
    uint8_t rule;
} gopc_state;
```

先頭の54バイトを `state.position[card_id]` で参照し、そのカードの位置を得る。位置の値はゲームごとの定義に従う。末尾の1バイト（オフセット54）は `state.rule` で参照し、ゲームと適用するルールを識別する。

## 局面の有効性

各ゲームの初期化関数は入力を検証し、成功時に有効な局面を生成する。有効な局面に合法手を適用すると、次の局面も有効になる。

合法手の判定、局面の参照、勝敗判定は、対象ゲームの有効な局面を前提とし、局面全体の再検証を省く。公開フィールドを直接書き換えた場合は、呼び出し側がルールIDとカード配置の整合性を保証する。

## カードID

54枚のカードに `0` から `53` までの固定IDを割り当てる。IDは、54バイトの位置情報の先頭を `0` とする添字として使う。たとえば先頭の1バイトには、スペードのエースの位置を格納する。

通常札（ID `0`〜`51`）は A、2〜10、J、Q、K のランク順に並べる。各ランクの4枚には ♠、♥、♣、♦ の順に連続したIDを割り当てる。

| ランク | ♠ 黒 | ♥ 赤 | ♣ 黒 | ♦ 赤 |
| --- | ---: | ---: | ---: | ---: |
| A | 0 | 1 | 2 | 3 |
| 2 | 4 | 5 | 6 | 7 |
| K | 48 | 49 | 50 | 51 |

通常札は偶数IDが黒、奇数IDが赤となる。色は `id & 1`（黒 = `0`、赤 = `1`）、スートは `id % 4`（表の左から `0`〜`3`）、ランクは整数除算で `id / 4 + 1`（A = `1`、K = `13`）で求める。

ID `52` はジョーカー、`53` は追加のジョーカーとする。どちらも通常札の色・スート・ランク判定の対象外とする。

### カードIDの公開定数

`gopc/card.h` は全54枚のカードIDを `#define` で公開する。通常札の定数名は `GOPC_CARD_<スート>_<ランク>` とする。

## シャッフル済みデッキの生成

ジョーカーの枚数ごとに共通関数を用意する。それぞれ、呼び出し側が用意した配列 `out_deck` に、対象の全カードを各1枚、配札に使う順番で書き込む。

```c
typedef uint32_t (*gopc_random_below)(void *rng_context, uint32_t upper_bound);

void gopc_shuffle_no_joker(uint8_t out_deck[52], gopc_random_below random_below, void *rng_context);
void gopc_shuffle_one_joker(uint8_t out_deck[53], gopc_random_below random_below, void *rng_context);
void gopc_shuffle_two_jokers(uint8_t out_deck[54], gopc_random_below random_below, void *rng_context);
```

| 関数 | 出力枚数 | 含むカードID |
| --- | ---: | --- |
| `gopc_shuffle_no_joker` | 52 | 通常札 `0`〜`51` |
| `gopc_shuffle_one_joker` | 53 | 通常札とジョーカー `52` |
| `gopc_shuffle_two_jokers` | 54 | 通常札とジョーカー `52`・`53` |

呼び出し側は出力配列、乱数関数、乱数関数に渡す引数 `rng_context` を指定する。シャッフル関数は乱数が必要になるたびに、受け取ったポインタをそのまま `random_below(rng_context, upper_bound)` の第1引数に渡す。乱数関数は `0` 以上 `upper_bound` 未満の整数を一様に返す。乱数関数が第1引数を使わない場合は `NULL` を指定できる。

カードIDを昇順に並べ、末尾から順に、まだ確定していない範囲から一様に選んだカードと交換する（Fisher–Yates 法）。乱数を使うのはデッキを作る段階だけとする。

`gopc_shuffle_no_joker` の出力は、そのまま [クロンダイクの配札関数](klondike.md#初期局面の生成) または[フリーセルの配札関数](freecell.md#公開api)に渡せる。

## 一手の判定と適用

各ゲームの一手を `can_<操作名>` と `do_<操作名>` の組で表す。両方に同じ局面と、その手に必要な引数（対象カードや移動先など）を渡す。

- `can_<操作名>` は、その局面で指定した手が合法なら `true`、それ以外なら `false` を返す。
- `do_<操作名>` は、指定した合法手を適用した新しい局面を返す。元の局面は別の手を試すときにも使える。

例えばクロンダイクの1枚めくりでは、ゲーム名を接頭辞にした `klondike_can_draw` で山札から引けるかを判定し、`klondike_do_draw` で山札の一番上の1枚を捨て札に移した局面を得る。

## ゲーム別の設計

- [クロンダイク](klondike.md)
- [フリーセル](freecell.md)
