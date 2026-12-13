# シンプルサイモン（Simple Simon）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/simple_simon.h` の `simple_simon_state` を配札から勝敗判定まで共通で使う。

10列の場札で同スートのK〜Aを揃え、完成した13枚を一手で組札へ移す。場札に重ねるときはスートを問わず、複数枚をまとめて動かすときは束の中のスートを揃える。

## ルールと配札

`gopc/simple_simon.h` の `simple_simon_deal` に通常札52枚を渡す。ルールIDは `GOPC_RULE_SIMPLE_SIMON_STANDARD`（`0x0E`）。

入力順に左から1列ずつ、底から先端へすべて表向きに配る。列0〜9の枚数は順に8・8・8・7・6・5・4・3・2・1枚。組札は空。山札やセルは使わない。

## 位置の1バイト

| 場所 | `base.position[card_id]` | 制約 |
| --- | --- | --- |
| 場札 | `10 × depth + column` | 列0〜9。各列の深さは底の0から連続する |
| 組札 | `0xD0` | 同じスートの13枚が同時に移る |

8枚配った列の先端がKなら、その下の7枚を残してK〜Aを積める。最大20枚、深さ19なので、列番号9を使っても位置の値は199以下となる。

## カードIDから位置を調べる

```c
bool simple_simon_get_position(const simple_simon_state *state, uint8_t card_id,
                               simple_simon_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_SIMPLE_SIMON_TABLEAU` | `column`、`index` |
| 組札 | `GOPC_SIMPLE_SIMON_FOUNDATION` | `suit`、KからAまでの並び順を表す `index` |

組札へ移した13枚は元の束の順序を保ち、Kを0、Qを1、Aを12とする。例えば列0の深さ7から始まるスペードの束を組札に移すと、♠Aの位置は場札の `(column, index) = (0, 19)` から組札の `(suit, index) = (0, 12)` に変わる。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `simple_simon_` とする。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `move_to_tableau(state, card_id, dest_column)` | 選んだ場札から先端までを別の列へ移す。2枚以上なら、束の中はすべて同じスートで、ランクが1ずつ下がること。空列へはどのランクでも置ける。札のある列では、移動先の先端のランクが選んだ札より1つ大きいこと。 |
| `move_to_foundation(state, card_id)` | 指定したKから先端のAまでが同スートで連続した13枚なら、まとめて組札へ移す。 |

束の長さは選んだ札の深さと列の枚数から決まる。場札間の移動では、作業用の空列数による枚数制限を設けない。組札への移動は明示的に行い、完成した組は場札へ戻せない。

`tableau_count(state, column)` と `tableau_card_at(state, column, index, out_id)` で列を読む。`is_suit_complete(state, suit)` は指定スートの13枚が組札にあれば真を返す。範囲外のスートは偽とする。

## 全合法手の列挙

`gopc/simple_simon_moves.h` で `simple_simon_move_kind` と `simple_simon_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t simple_simon_get_legal_moves(const simple_simon_state *state,
                                    simple_simon_move *out_moves, size_t capacity);
simple_simon_state simple_simon_do_move(const simple_simon_state *state, simple_simon_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_SIMPLE_SIMON_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id` |
| `GOPC_SIMPLE_SIMON_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |

同スートのK〜Aが完成したら、KのIDを指定する組札への移動を1件返す。完成した束やその一部を別の列へ移せる場合は、その移動もすべて含める。

## 勝敗と確認例

4スートがすべて組札にあれば勝利。未勝利で、組札への移動も別の列への移動もできなければ敗北。

- ID昇順なら列0は0〜7、列2は16〜23、列3は24〜30、列9は51の1枚だけになる。
- ♠7・♠6の束は♥8の上へ移せる。♠7・♥6の束は同じ移動先でもまとめて動かせない。先端の♥6だけなら別の列の♣7へ移せる。
- 最長の列で深さ7のKから13枚を組札へ移すと、深さ0〜6の7枚が元の順序で残る。
