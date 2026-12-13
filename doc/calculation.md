# カルキュレーション（Calculation）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/calculation.h` の `calculation_state` を配札から勝敗判定まで共通で使う。

4列の組札をそれぞれ異なる間隔で進め、すべてKまで積む。スートと色は問わない。

## ルールと配札

`gopc/calculation.h` の `calculation_deal` に通常札52枚を渡す。ルールIDは `GOPC_RULE_CALCULATION_STANDARD`（`0x09`）。

デッキの先頭から最初に現れるA、2、3、4を1枚ずつ取り出し、組札の列0〜3にそれぞれ置く。残った札の順序を保ち、最初の1枚を捨て札に、残る47枚を山札の底から積む。場札4列は空で始める。

## 位置の1バイト

| 場所 | `base.position[card_id]` | 制約 |
| --- | --- | --- |
| 場札 | `4 × depth + column` | 列0〜3。残り48枚が1列に集中しても最大値は `0xBF` |
| 山札 | `0xC0 + i` | 底から0〜46。最大の番号から引く |
| 捨て札 | `0xF0` | 最大1枚 |
| 組札 | `0xF4 + column` | 列0〜3。各列のランクは13枚まで重複しないため、列とランクから順番が決まる |

## 組札の進め方

組札の列番号を `c`、現在の枚数を `n` とする。次のランクは `((n + 1) × (c + 1) - 1) % 13 + 1`。13枚揃った列は完成とする。

| 列 | 間隔 | 積む順序 |
| --- | ---: | --- |
| 0 | 1 | A、2、3、4、5、6、7、8、9、10、J、Q、K |
| 1 | 2 | 2、4、6、8、10、Q、A、3、5、7、9、J、K |
| 2 | 3 | 3、6、9、Q、2、5、8、J、A、4、7、10、K |
| 3 | 4 | 4、8、Q、3、7、J、2、6、10、A、5、9、K |

## カードIDから位置を調べる

```c
bool calculation_get_position(const calculation_state *state, uint8_t card_id,
                              calculation_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_CALCULATION_TABLEAU` | `column`、`index` |
| 山札 | `GOPC_CALCULATION_STOCK` | `index` |
| 捨て札 | `GOPC_CALCULATION_WASTE` | `kind` のみ |
| 組札 | `GOPC_CALCULATION_FOUNDATION` | `column`、その列の積む順序に従う `index` |

組札の `index` は上の順序表で先頭を0とした位置になる。例えば列1は2から始まり、Qは `index = 5`、次のAは `index = 6` になる。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `calculation_` とする。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `draw(state)` | 捨て札が空で山札があるとき、山札の先端1枚を捨て札にする。 |
| `move_to_tableau(state, card_id, dest_column)` | 捨て札1枚を指定した場札の先端に置く。場札間の移動はできない。 |
| `move_to_foundation(state, card_id, dest_column)` | 捨て札または場札の先端1枚が、指定した組札の次のランクと一致するときに移す。 |

`stock_count(state)`、`waste_top(state, out_id)`、`tableau_count(state, column)`、`tableau_card_at(state, column, index, out_id)`、`foundation_top(state, column, out_id)` で盤面を読む。`next_rank(state, column, out_rank)` は次のランクを `uint8_t *out_rank` に書き、成功時に真を返す。完成済み・列番号の範囲外・出力先が `NULL` の場合は偽を返し、出力先を変更しない。

## 全合法手の列挙

`gopc/calculation_moves.h` で `calculation_move_kind` と `calculation_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t calculation_get_legal_moves(const calculation_state *state,
                                   calculation_move *out_moves, size_t capacity);
calculation_state calculation_do_move(const calculation_state *state, calculation_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_CALCULATION_MOVE_DRAW` | `draw` | なし |
| `GOPC_CALCULATION_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |
| `GOPC_CALCULATION_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id`、`dest_column` |

場札と組札のどちらへ移す場合も列番号を指定する。同じランクを受け入れる組札が複数あれば、それぞれ別の手になる。ID昇順の配札直後は捨て札の♥A（ID `1`）を場札の各列に置く4手だけがある。

## 勝敗と確認例

4列すべてが13枚で勝利。未勝利で山札と捨て札が空になり、どの場札の先端も組札に移せなければ敗北。

ID昇順では組札の初期IDが0・4・8・12、捨て札が1、山札の先端が51。捨て札を場札へ移す前はドローできない。組札の列1ではQの次がAになる。
