# ゴルフ（Golf）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/golf.h` の `golf_state` を配札から勝敗判定まで共通で使う。

場札7列をすべて取り除く。山札から引いた札と場札から取った札は同じ手札の山に重ね、一番上の1枚が次に取れる札を決める。

## ルールと配札

`gopc/golf.h` の `golf_deal` に、通常札52枚、または通常札にジョーカーを1枚（ID 52）か2枚（ID 52・53）加えたデッキを渡す。ジョーカー枚数はデッキから決まる。ルールIDでAとKの扱いを選ぶ。

| ID | 定数名 | AとK |
| --- | --- | --- |
| `0x06` | `GOPC_RULE_GOLF_NO_LOOP` | 隣接しない |
| `0x07` | `GOPC_RULE_GOLF_LOOP` | 双方向に隣接する |

先頭の1枚を手札にし、続く35枚を左から1列ずつ各5枚、すべて表向きに配る。残る16〜18枚を入力順に山札の底から積む。

## 位置の1バイト

| 場所 | `base.position[card_id]` | 順序 |
| --- | --- | --- |
| 場札 | `5 × column + depth` | 列0〜6、深さ0〜4。各列の最大の深さが先端 |
| 山札 | `0x30 + i` | 底が0。最大の番号から引く |
| 手札 | `0x50 + i` | 最初の札が0。追加のたびに番号を1増やす。最大54枚 |

## カードIDから位置を調べる

```c
bool golf_get_position(const golf_state *state, uint8_t card_id,
                       golf_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_GOLF_TABLEAU` | `column`、`index` |
| 山札 | `GOPC_GOLF_STOCK` | `index` |
| 手札 | `GOPC_GOLF_HAND` | 最初の手札を0とする `index` |

ID昇順の54枚で配ると、追加のジョーカー（ID `53`）は山札の `index = 17` にある。最初の一手で引くと手札の `index = 1` になる。52枚で配った局面ではID `52`・`53` ともに取得できない。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `golf_` とする。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `draw(state)` | 山札があれば先端の1枚を無条件で手札に重ねる。再配布は行わない。 |
| `move_to_hand(state, card_id)` | 指定した場札が列の先端にあり、手札の一番上とランク差が1なら取れる。循環ルールではAとKも取れる。どちらかがジョーカーならランクを問わない。 |

ジョーカーの判定を通常札のランク取得より先に行う。`stock_count(state)`、`hand_top(state, out_id)`、`tableau_count(state, column)`、`tableau_card_at(state, column, index, out_id)` で盤面を読む。

## 全合法手の列挙

`gopc/golf_moves.h` で `golf_move_kind` と `golf_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t golf_get_legal_moves(const golf_state *state,
                            golf_move *out_moves, size_t capacity);
golf_state golf_do_move(const golf_state *state, golf_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_GOLF_MOVE_DRAW` | `draw` | なし |
| `GOPC_GOLF_MOVE_TO_HAND` | `move_to_hand` | `card_id` |

山札からのドローと場札から取る手を両方含める。ID昇順の52枚で始めると、ドローと列0の♥2（ID `5`）を取る手の計2手になる。

## 勝敗と確認例

場札が空なら勝利。場札が残り、山札が空で、どの列の先端も取れなければ敗北。

ID昇順の52枚なら最初の手札は♠A（0）、列0の先端は♥2（5）。♥2を取ると、その列の次の先端は♠2（4）になる。同ランクなので続けて取れない。最初に山札を引く場合は♦K（51）が手札になる。
