# フリーセル

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/freecell.h` の `freecell_state` を配札から勝敗判定まで共通で使う。

## ルールと初期配置

通常札52枚をすべて表向きに配る。場札は8列、フリーセルは各1枚を置ける4枠、組札はスートごとに4組とする。組札へ移した札はそこに残る。標準ルールのIDは `GOPC_RULE_FREECELL_STANDARD`（`0x05`）である。

C++版と同じ配札を再現するため、入力の先頭から1列ずつ、底から先端へ配る。左から4列には各7枚、残る4列には各6枚。フリーセルと組札は空で始める。例えばID昇順のデッキなら、列0は `0〜6`、列3は `21〜27`、列4は `28〜33`、列7は `46〜51` になる。

## カードIDと位置の1バイト

`state.base.position[card_id]` に次の値を格納する。フリーセルでは配った直後から列の中に同ランクの札が並ぶことがあるため、表向きの札も列と深さの両方を記録する。

| 置き場所 | 位置の値 | 読み方 |
| --- | --- | --- |
| 場札 | `8 × depth + column` | 列は左から `0〜7`、深さは底を `0` とする。位置を8で割った余りが列、整数商が深さ。 |
| フリーセル | `0xA0 + cell` | 枠番号は左から `0〜3`。各枠に最大1枚。 |
| 組札 | `0xB0` | スートとランクはカードIDから分かる。各スートでAから連続する。 |
| ゲーム外 | `GOPC_POSITION_OUTSIDE`（`0xFF`） | ジョーカー2枚（ID `52`・`53`）に使う。 |

同じ列の深さは0から欠番なく並ぶ。初期札が残る列では、その先端の1枚と追加した札が赤黒交互の降順になり、その部分は最大13枚である。したがって7枚配る列は最大 `6 + 13 = 19` 枚、6枚配る列は最大18枚。一度空になった列は最大13枚となる。最大深さ18と列番号7を使っても位置の値は `0x97` 以下で、フリーセルの領域と重ならない。

## 合法手

| 移動先 | 移せる札と条件 |
| --- | --- |
| フリーセル | 場札の先端1枚を、番号が最も小さい空きセルへ移す。4枠とも埋まっていれば移せない。 |
| 組札 | 場札の先端またはセルの1枚を、同じスートの組札へ移す。空ならA、その後は現在の先端よりランクが1つ大きい札を置く。 |
| 場札 | セルの1枚、または別の列で選んだ札から先端までを移す。移動先が空ならどのランクでも置ける。札があれば、移す並びの底の札は、移動先の先端と異なる色でランクが1つ小さいこと。 |

場札から複数枚を一手で移すには、選んだ札から先端までがすべて赤黒交互で、ランクが1ずつ下がっていることが必要。さらに移せる枚数には、1枚ずつ移すための空き場所から決まる上限がある。

空きセル数を `F`、作業に使える空列数を `E` とすると、移動可能枚数の上限は **(F + 1) × 2ᴱ** 枚となる。

どちらも移動前に数える。移動先にする空列は作業用から除く。例えば空きセル1枠、空列1列なら、札のある別の列へは最大4枚、その空列自体へは最大2枚。移した結果として空く移動元の列も計算には含めない。

## 公開API

公開ヘッダーは `gopc/freecell.h` とする。以下の `state` は有効な局面を指す `const freecell_state *`、カードID・列番号・セル番号・スート・添字は `uint8_t` とする。

```c
bool freecell_deal(const uint8_t *deck, size_t count, uint8_t rule,
                   freecell_state *out_state);
```

`gopc_shuffle_no_joker` の出力か保存済みのデッキを渡せる。ポインタ、52枚のIDの範囲と重複、ルールIDを検証し、成功時だけ `out_state` に初期局面を書き込む。

| 操作 | 合法手の判定 | 一手の適用 | 引数 |
| --- | --- | --- | --- |
| セルへ | `freecell_can_move_to_cell` | `freecell_do_move_to_cell` | `state, card_id` |
| 組札へ | `freecell_can_move_to_foundation` | `freecell_do_move_to_foundation` | `state, card_id` |
| 場札へ | `freecell_can_move_to_tableau` | `freecell_do_move_to_tableau` | `state, card_id, dest_column` |

`can` は範囲外のカードID・列番号や違法手に `false` を返す。`do` は同じ引数で `can` が真になることを前提に、新しい `freecell_state` を値で返す。複数枚移動の `card_id` は移す並びの底の札を指定する。移動元の列や移す枚数は局面から求める。

| 局面の参照 | 結果 |
| --- | --- |
| `freecell_tableau_count(state, column)` | 指定列の枚数を `uint8_t` で返す。空列・範囲外の列は0。 |
| `freecell_tableau_card_at(state, column, index, out_card_id)` | 列の底を0として、指定位置の札を取得する。 |
| `freecell_cell_card(state, cell, out_card_id)` | 指定セルの札を取得する。 |
| `freecell_foundation_top(state, suit, out_card_id)` | 指定スートの組札の先端を取得する。 |

カードを取得する関数は成功時に `uint8_t *out_card_id` にIDを書き、`true` を返す。対象が空、指定が範囲外、または出力先が `NULL` なら `false` を返し、出力先を変更しない。

## カードIDから位置を調べる

```c
bool freecell_get_position(const freecell_state *state, uint8_t card_id,
                           freecell_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_FREECELL_TABLEAU` | `column`、`index` |
| フリーセル | `GOPC_FREECELL_CELL` | 左からの枠番号 `cell`（0〜3） |
| 組札 | `GOPC_FREECELL_FOUNDATION` | `suit`、Aを0とする `index` |

ID昇順の配札で♠6（ID `20`）を列2から列3の♦7に重ねると、`kind` は `GOPC_FREECELL_TABLEAU` のまま、`(column, index)` は `(2, 6)` から `(3, 7)` に変わる。

## 全合法手の列挙

`gopc/freecell_moves.h` で `freecell_move_kind` と `freecell_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t freecell_get_legal_moves(const freecell_state *state,
                                freecell_move *out_moves, size_t capacity);
freecell_state freecell_do_move(const freecell_state *state, freecell_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_FREECELL_MOVE_TO_CELL` | `move_to_cell` | `card_id` |
| `GOPC_FREECELL_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id` |
| `GOPC_FREECELL_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |

セルへの移動では空き番号が最小のセルを自動で選ぶため、移せる札1枚につき1手となる。場札への移動は空列も移動先ごとに数え、束の移動上限を適用する。

ID昇順の初期局面では、各列の先端をセルに移す8手と、♠6（ID `20`）を列3に移す1手の計9手。容量4で取得すると戻り値は9で、配列にはID `6`、`13`、`20`、`27` のセル移動が順に入る。

## 勝敗と確認例

- `freecell_is_won(state)` は通常札52枚がすべて組札にあるときに真を返す。
- `freecell_is_lost(state)` は未勝利で、現在の局面に合法手が1つもないときに真を返す。往復できる手が残っていれば対局は継続する。
- 昇順デッキでは、列2の先端の♠6（ID `20`）を列3の♦7（ID `27`）へ移せる。移動後の `base.position[20]` は `8 × 7 + 3 = 59`、元の列の先端はID `19` になる。
- 最大列の確認には、7枚配る列の先端をKにし、QからAまでを交互色で積む。底から19枚すべてを読み出せること、13枚の並びを移す際にも空き場所による上限が適用されることを確認する。
