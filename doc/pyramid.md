# ピラミッド（Pyramid）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/pyramid.h` の `pyramid_state` を配札から勝敗判定まで共通で使う。

7段の場札28枚を取り除く。Kは単独で、ほかの通常札は合計13のペアで取り除く。ジョーカーは任意のもう1枚と組にできる。

## ルールと配札

`gopc/pyramid.h` の `pyramid_deal` に通常札52枚とジョーカー2枚を含む54枚を渡す。ルールIDは `GOPC_RULE_PYRAMID_STANDARD`（`0x08`）。

入力中のジョーカーを取り分け、通常札の順序を保つ。先頭から上段1枚、次の段2枚という順で各段を左から右へ埋める。残り24枚は入力順に山札の底から積む。手札と捨て札は空。ジョーカーはID 52を枠0、53を枠1に置く。

## 位置の1バイト

| 場所 | `base.position[card_id]` | 制約 |
| --- | --- | --- |
| 場札 | `row × (row + 1) / 2 + column` | 上から段0〜6、左から列0〜`row`。除去後もほかの札の場所を保つ |
| 山札 | `0x20 + i` | 底から0〜23 |
| 捨て札 | `0x40 + i` | 底から0〜23 |
| 手札 | `0x60` | 最大1枚 |
| ジョーカー枠 | `0x70 + slot` | 枠0・1 |
| 除去済み | `0x80` | 取り除いた通常札とジョーカー |

## カードIDから位置を調べる

```c
bool pyramid_get_position(const pyramid_state *state, uint8_t card_id,
                          pyramid_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_PYRAMID_FIELD` | `row`、`column`。ほかの札を除去しても座標は変わらない |
| 山札 | `GOPC_PYRAMID_STOCK` | `index` |
| 捨て札 | `GOPC_PYRAMID_DISCARD` | `index` |
| 手札 | `GOPC_PYRAMID_HAND` | `kind` のみ |
| ジョーカー枠 | `GOPC_PYRAMID_JOKER` | 枠番号 `slot`（0・1） |
| 除去済み | `GOPC_PYRAMID_REMOVED` | `kind` のみ |

ID昇順の配札ではID `21` は `(row, column) = (6, 0)`、ID `52` はジョーカー枠0にある。この2枚を組にして除去した後は、どちらも `true` を返し、`kind` は `GOPC_PYRAMID_REMOVED` になる。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `pyramid_` とする。選択できるのは手札、捨て札の先端、枠に残るジョーカー、露出した場札。最下段の場札はすべて露出している。ほかの段の `(r, c)` は、`(r + 1, c)` と `(r + 1, c + 1)` が両方とも空くと露出する。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `remove_king(state, card_id)` | 選択できるKを1枚取り除く。 |
| `remove_pair(state, first_id, second_id)` | 移動前に両方とも選択できる別々の札を指定する。通常札なら合計13、少なくとも一方がジョーカーなら任意の組を認める。 |
| `draw(state)` | 山札があれば、現在の手札を捨て札の上に置いてから山札の先端を新しい手札にする。手札が空なら引くだけでよい。 |
| `redeal(state)` | 山札が空で捨て札があるとき、捨て札全体を裏返して山札にする。手札はそのまま保持する。回数は無制限。 |

山札と捨て札が両方空のとき、C++版では再配布しても局面が変わらない。C版ではこの場合に `pyramid_can_redeal` が偽を返す設計とする。

`can_select_for_remove(state, card_id)` は選択可否だけを返し、対応する `do` は持たない。盤面は `field_card_at(state, row, column, out_id)`、`joker_at(state, slot, out_id)`、`hand_card(state, out_id)`、`discard_top(state, out_id)`、`stock_count(state)` で読む。

## 全合法手の列挙

`gopc/pyramid_moves.h` で `pyramid_move_kind` と `pyramid_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t pyramid_get_legal_moves(const pyramid_state *state,
                               pyramid_move *out_moves, size_t capacity);
pyramid_state pyramid_do_move(const pyramid_state *state, pyramid_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_PYRAMID_MOVE_DRAW` | `draw` | なし |
| `GOPC_PYRAMID_MOVE_REDEAL` | `redeal` | なし |
| `GOPC_PYRAMID_MOVE_REMOVE_KING` | `remove_king` | `first_id` |
| `GOPC_PYRAMID_MOVE_REMOVE_PAIR` | `remove_pair` | `first_id`、`second_id` |

Kの単独除去は `first_id` にKを入れ、`second_id` は `GOPC_CARD_INVALID` とする。ペアは `first_id < second_id` に揃え、IDの組の辞書順で1回ずつ列挙する。例えばジョーカー同士は `(52, 53)` の1手。KとジョーカーのペアはK単独の除去とは別の手になる。選択可否だけを返す `can_select_for_remove` は列挙しない。

## 勝敗と確認例

場札28枚を取り除けば勝利。未勝利で、現在および山札めくり・再配布だけで到達できる全局面に単独除去もペア除去もなければ敗北。判定用の局面で、次の操作がないか同一局面が再登場するまで調べる。

ID昇順なら段5の左端（15）を覆うのは21と22。片方を除去しただけでは15を選べない。最初の2回のドローでは51、50の順に引き、手札は50、捨て札の先端は51になる。
