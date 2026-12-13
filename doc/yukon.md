# ユーコン（Yukon）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/yukon.h` の `yukon_state` を配札から勝敗判定まで共通で使う。

表札を1枚選ぶと、その札から先端までを順序のまま移せる。束の途中に同じ色や同じランクが続いてもよい。置けるかどうかは、選んだ札と移動先の先端で判定する。

## ルールと配札

`gopc/yukon.h` の `yukon_deal` に通常札52枚を渡す。ルールIDは `GOPC_RULE_YUKON_STANDARD`（`0x0A`）。

入力の先頭から列0〜6を順に完成させる。列0は表1枚。列 `c`（1〜6）は裏札を `c` 枚置き、その上に表札を5枚置く。初期枚数は左から1・6・7・8・9・10・11枚。組札は空で、山札は使わない。

## 位置の1バイト

表札の並びを正確に復元するため、底の札に列番号を持たせ、ほかの札にはすぐ下のカードIDを持たせる。最上位ビットが1なら裏向きとする。組札とゲーム外は先に判別する。

| 場所 | `base.position[card_id]` |
| --- | --- |
| 表向きで列の底 | `0x40 + column`（列0〜6） |
| 裏向きで列の底 | `0xC0 + column` |
| 表向きで下に札がある | すぐ下のカードID（0〜51） |
| 裏向きで下に札がある | `0x80 + すぐ下のカードID` |
| 組札 | `0x50`。スートごとにAから連続する |

列内で同じ札の上に直接置ける札は1枚だけ。下の札をたどると必ずその列の底に達する。裏札は底側にまとまる。束を移すときは、選んだ札の位置を移動先の先端IDか空列の底の値に更新すれば、後続の札も一緒に移る。

## カードIDから位置を調べる

```c
bool yukon_get_position(const yukon_state *state, uint8_t card_id,
                        yukon_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_YUKON_TABLEAU` | `column`、裏札を含む `index`、表向きなら `face_up = true` |
| 組札 | `GOPC_YUKON_FOUNDATION` | `suit`、Aを0とする `index` |

場札は直下の札を底までたどり、底の列番号と、たどったカードIDの数を返す。表裏は問い合わせた札自身の向きによる。ID昇順の配札ではID `1` は列1の底の裏札、ID `2` は同じ列の `index = 1` にある表札になる。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `yukon_` とする。C++版と既存のユーコンアプリに合わせ、裏札を開く操作を独立した一手とする。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `open(state, card_id)` | 列の先端の裏札を表にする。移動で露出した時点では裏向きのまま。 |
| `move_to_tableau(state, card_id, dest_column)` | 表札を選び、束を別の列へ移す。移動先の先端が表向きで、選んだ札と色が異なりランクが1つ大きいときに置ける。空列はKで始まる束を受け入れる。 |
| `move_to_foundation(state, card_id)` | 場札の先端の表札を、同スートでAからKまで昇順に移す。組札からは移動できない。 |

`tableau_count(state, column)`、`tableau_card_at(state, column, index, out_id, out_face_up)`、`foundation_top(state, suit, out_id)` で盤面を読む。場札の参照は `bool *out_face_up` に表裏も返す。両出力先が有効な場合に限り書き込む。

`is_safe_to_move_to_foundation(state, card_id)` は、組札への移動をアプリが自動で行うときの判断に使う。組札へ移せる札のうち、Aまたは1つ下のランクの4枚がすべて組札にある札に限って真を返す。手動の移動にはこの制限を設けない。

## 全合法手の列挙

`gopc/yukon_moves.h` で `yukon_move_kind` と `yukon_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t yukon_get_legal_moves(const yukon_state *state,
                             yukon_move *out_moves, size_t capacity);
yukon_state yukon_do_move(const yukon_state *state, yukon_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_YUKON_MOVE_OPEN` | `open` | `card_id` |
| `GOPC_YUKON_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id` |
| `GOPC_YUKON_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |

先端の裏札を開く操作は独立した1手。場札の移動は表向きの各札を束の先頭候補とし、束の途中の並びを問わない。組札への移動は `is_safe_to_move_to_foundation` が偽でも `can_move_to_foundation` が真なら含める。

## 勝敗と確認例

52枚すべてが組札にあれば勝利。未勝利で、開ける裏札も合法な移動もなければ敗北。

- ID昇順なら列1は裏の1と表の2〜6。底の `base.position[1]` は `0xC1`、その上の `base.position[2]` は `1`。列1の表札がすべて移動した後にID 1を開くと、`base.position[1]` は `0x41` になる。
- ♠7・♣3・♦9の順に並ぶ表札を♠7から選べば、♥8の上へ3枚まとめて移せる。♠8の上には置けない。
