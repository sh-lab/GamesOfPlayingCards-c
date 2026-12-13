# 四つ葉のクローバー（Four Leaf Clover）

4×4の場から同スートの札を選び、合計15の数札またはJ・Q・Kの3枚を取り除く。空いた枠には山札から順に補充する。

## ルールと配札

`gopc/four_leaf_clover.h` の `four_leaf_clover_deal` には、通常札から10を4枚（ID 36〜39）除いた48枚を渡す。ルールIDは `GOPC_RULE_FOUR_LEAF_CLOVER_STANDARD`（`0x0D`）。

`gopc_shuffle_no_joker` を使う場合、呼び出し側で10だけを除き、残りの入力順を保つ。先頭16枚を左上から行ごとに左から右へ配り、残る32枚は入力の先頭側から補充に使う。

## 位置の1バイト

| 場所 | `position[card_id]` | 読み方 |
| --- | --- | --- |
| 場札 | `4 × row + column` | 行・列とも0〜3。枠番号は0〜15 |
| 山札 | `0x20 + i` | 次に補充する札を0とし、補充後は残りを0から振り直す |
| 除去済み | `0x50` | 取り除いた札 |
| ゲーム外 | `GOPC_POSITION_OUTSIDE`（`0xFF`） | 10の4枚とジョーカー2枚 |

## カードIDから位置を調べる

```c
bool four_leaf_clover_get_position(const gopc_state *state, uint8_t card_id,
                                   four_leaf_clover_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 場札 | `GOPC_FOUR_LEAF_CLOVER_FIELD` | `field_card_at` に渡せる枠番号 `slot`（0〜15） |
| 山札 | `GOPC_FOUR_LEAF_CLOVER_STOCK` | 次に補充する札を0とする `index` |
| 除去済み | `GOPC_FOUR_LEAF_CLOVER_REMOVED` | `kind` のみ |

枠2と枠9を同時に空けると、山札の `index = 0` の札は枠2へ、`index = 1` の札は枠9へ移る。取り除いた札の `kind` は `GOPC_FOUR_LEAF_CLOVER_REMOVED` になる。10の4枚とジョーカー2枚はゲーム外なので `false` を返す。

## 操作と参照

[共通のAPI表記](architecture.md#ゲーム別apiの読み方) に従い、接頭辞は `four_leaf_clover_` とする。

`remove(state, card_ids, count)` は `const uint8_t *card_ids` と `size_t count` を受け取る。指定するのは場にある互いに異なる同スートの札。次のどちらかを満たす組を、指定順にかかわらず一手で取り除く。

- Aを1とするA〜9の数札で合計15。最少2枚、最多5枚（A・2・3・4・5）。
- J・Q・Kを各1枚、計3枚。

`can_remove` は配列が `NULL` の場合や枚数が2〜5の範囲外の場合にも偽を返す。`do_remove` は選んだ札をすべて取り除いてから、空き枠を番号の小さい順に埋める。山札が尽きた後の空き枠はそのまま残す。

`field_card_at(state, slot, out_id)` で枠のカードIDを、`stock_count(state)` で残りの山札枚数を取得する。

## 勝敗と確認例

対象の48枚をすべて除去すれば勝利。未勝利で場に取り除ける組が1つもなければ、山札が残っていても敗北。

- 10を除いたID昇順なら、枠0〜15にはID 0〜15が入り、次の補充はID 16から始まる。
- 枠2に♣6、枠9に♣9があるとき、枠9の札を先に指定しても、補充は枠2、枠9の順に行う。山札が1枚なら枠2だけが埋まる。♣6と♠9は合計15でもスートが異なるため除去できない。
