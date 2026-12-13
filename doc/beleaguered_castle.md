# 包囲された城（Beleaguered Castle）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/beleaguered_castle.h` の `beleaguered_castle_state` を配札から勝敗判定まで共通で使う。

4枚のAを組札に置いて始め、場札8列の先端から1枚ずつ移す。すべての札が表向きで、山札や一時保管用のセルは使わない。

## ルールと配札

`gopc/beleaguered_castle.h` の `beleaguered_castle_deal` に通常札52枚を渡す。ルールIDは `GOPC_RULE_BELEAGUERED_CASTLE_STANDARD`（`0x0C`）。

入力から各スートのAを取り出し、それぞれの組札に置く。残り48枚は入力順を保ち、左から1列ずつ各6枚を底から積む。

## 位置の1バイト

| 場所 | `base.position[card_id]` | 制約 |
| --- | --- | --- |
| 場札 | `8 × depth + column` | 列0〜7。各列の深さは底の0から連続する |
| 組札 | `0xB0` | 各スートでAから連続し、最大ランクの札が先端 |

場札で積める最長の降順はK〜2の12枚。最初に配った6枚のうち、先端の下にある5枚を加えても最大17枚なので、位置の値は `0x87` 以下となる。

## カードIDから位置を調べる

```c
bool beleaguered_castle_get_position(const beleaguered_castle_state *state, uint8_t card_id,
                                     beleaguered_castle_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_BELEAGUERED_CASTLE_TABLEAU` | `column`、`index` |
| 組札 | `GOPC_BELEAGUERED_CASTLE_FOUNDATION` | `suit`、Aを0とする `index` |

ID昇順の配札では♠A（ID `0`）は組札の `(suit, index) = (0, 0)`、♠2（ID `4`）は場札の `(column, index) = (0, 0)` になる。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `beleaguered_castle_` とする。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `move_to_foundation(state, card_id)` | 場札の先端1枚を、同スートの組札にランクが1つ上がる順で置く。組札からは移動できない。 |
| `move_to_tableau(state, card_id, dest_column)` | 場札の先端1枚を別の列へ移す。移動先が空ならどのランクでもよい。札があれば、その先端よりランクが1つ小さい札を置ける。色とスートは問わない。 |

`tableau_count(state, column)`、`tableau_card_at(state, column, index, out_id)`、`foundation_top(state, suit, out_id)` で盤面を読む。

## 全合法手の列挙

`gopc/beleaguered_castle_moves.h` で `beleaguered_castle_move_kind` と `beleaguered_castle_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t beleaguered_castle_get_legal_moves(const beleaguered_castle_state *state,
                                          beleaguered_castle_move *out_moves, size_t capacity);
beleaguered_castle_state beleaguered_castle_do_move(const beleaguered_castle_state *state, beleaguered_castle_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_BELEAGUERED_CASTLE_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id` |
| `GOPC_BELEAGUERED_CASTLE_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |

移動元は各列の先端1枚。例えば空列が2つあれば、同じ札をそれぞれの空列に移す2手を両方含める。

## 勝敗と確認例

52枚すべてが組札にあれば勝利。未勝利で、どの列の先端からも組札や別の列へ動かせなければ敗北。

ID昇順なら組札は0〜3、列0は4〜9、列7は46〜51。列0の♠2（4）は上に5枚あるため、配札直後には組札へ移せない。♠6と♣7が別々の列の先端にあれば、同じ黒でも♠6を♣7に重ねられる。
