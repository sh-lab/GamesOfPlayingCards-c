# キャンフィールド（Canfield）

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/canfield.h` の `canfield_state` を配札から勝敗判定まで共通で使う。

最初に組札へ置いたカードのランクを全スートの開始ランクにする。組札はKからAへ、場札はAからKへと循環する。

## ルールと配札

`gopc/canfield.h` の `canfield_deal` に通常札52枚を渡す。ルールIDは `GOPC_RULE_CANFIELD_STANDARD`（`0x0B`）。

最初の13枚を予備札の底から積み、14枚目を組札の最初の1枚にする。続く4枚は左から場札4列に1枚ずつ表向きに置く。残る34枚は山札の底から積む。捨て札は空。予備札は一番上の1枚を使える。

## 位置の1バイト

| 場所 | `base.position[card_id]` | 読み方 |
| --- | --- | --- |
| 場札の底 | `0x40 + column` | 列0〜3 |
| 底以外の場札 | すぐ下のカードID（0〜51） | 下の札をたどると必ず1つの列の底に達する |
| 予備札 | `0x50 + i` | 底から0〜12 |
| 山札 | `0x60 + i` | 底から0〜33 |
| 捨て札 | `0x90 + i` | 底から0〜33 |
| 最初に配った組札1枚 | `0xC0` | この札のランクが全スートの開始ランク |
| 以降の組札 | `0xC1` | 各スートの枚数には最初の1枚も含める |

場札は1枚の上に直接置く札を最大1枚とし、循環するランクの並びをカードIDで保持する。最初の組札は最後まで専用の位置値を持つため、組札が13枚になった後も開始ランクが分かる。開始ランクを `b`、そのスートの組札枚数を `n` とすると、次に置くランクは `(b - 1 + n) % 13 + 1`。13枚でその組は完成する。

## カードIDから位置を調べる

```c
bool canfield_get_position(const canfield_state *state, uint8_t card_id,
                           canfield_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_CANFIELD_TABLEAU` | `column`、`index` |
| 予備札 | `GOPC_CANFIELD_RESERVE` | `index` |
| 山札 | `GOPC_CANFIELD_STOCK` | `index` |
| 捨て札 | `GOPC_CANFIELD_WASTE` | `index` |
| 組札 | `GOPC_CANFIELD_FOUNDATION` | `suit`、開始ランクを0とする `index` |

場札は直下の札を底までたどって列と深さを求める。組札は最初の1枚も同じ `kind` とし、`index` は `(rank + 13 - b) % 13` で求める。開始ランクが4ならKは9、Aは10になる。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `canfield_` とする。

| `can` / `do` の操作 | 条件と結果 |
| --- | --- |
| `draw(state)` | 山札があれば、先端から順に3枚（残りが3枚未満ならすべて）を捨て札へ重ねる。最後の1枚が使用可能になる。 |
| `redeal(state)` | 山札が空で捨て札があれば、捨て札全体を裏返して山札にする。回数は無制限。 |
| `move_to_foundation(state, card_id)` | 予備札、捨て札、場札のいずれかの先端1枚を、同スートの次のランクなら組札へ移す。 |
| `move_to_tableau(state, card_id, dest_column)` | 予備札・捨て札の先端1枚、または別の場札列の先端1枚か列全体を移す。列全体を指定するときは底のカードIDを渡す。 |

場札には赤黒交互にランクを1つずつ下げて積む。Aには異なる色のKを置ける。列全体を移すときも並び全体がこの条件を満たす必要がある。途中からの複数枚移動と組札からの移動はできない。

場札の列が空くと、同じ一手の中で予備札の先端を自動補充する。空列が複数ある場合は左から埋める。予備札を使い切った後の空列には、どのランクからでも置ける。

`foundation_base_rank(state)` は開始ランクを `uint8_t` で返す。ほかに `stock_count(state)`、`waste_count(state)`、`reserve_count(state)`、`waste_top(state, out_id)`、`reserve_top(state, out_id)`、`tableau_count(state, column)`、`tableau_card_at(state, column, index, out_id)`、`foundation_top(state, suit, out_id)` を用意する。

## 全合法手の列挙

`gopc/canfield_moves.h` で `canfield_move_kind` と `canfield_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t canfield_get_legal_moves(const canfield_state *state,
                                canfield_move *out_moves, size_t capacity);
canfield_state canfield_do_move(const canfield_state *state, canfield_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_CANFIELD_MOVE_DRAW` | `draw` | なし |
| `GOPC_CANFIELD_MOVE_REDEAL` | `redeal` | なし |
| `GOPC_CANFIELD_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id` |
| `GOPC_CANFIELD_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |

場札から別の列へ移す場合は、先端1枚と底からの列全体を調べる。1枚しかない列では同じ移動を1件だけ返す。予備札から空列への自動補充は、列を空けた手の結果に含める。

## 勝敗と確認例

52枚すべてが組札にあれば勝利。未勝利で、現在およびドローと再配布だけで到達できる全局面に組札・場札への移動がなければ敗北。判定中の再配布は1回で十分。札を移動しない限り2回目の再配布後は1回目と同じ局面になる。

ID昇順なら予備札の先端は♠4（12）、最初の組札は♥4（13）、場札は14〜17。♣4（14）を組札に移すと列0に♠4が補充され、予備札は12枚になる。初回のドローでは51、50、49を順にめくる。
