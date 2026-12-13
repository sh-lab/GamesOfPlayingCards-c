# クロンダイクの設計案

> [ゲーム別の局面型](architecture.md#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は未実装。移行後は `gopc/klondike.h` の `klondike_state` を配札から勝敗判定まで共通で使う。

## 対象ルールと初期配置

開始時に、山札のめくり枚数（1枚・3枚）と再配布の可否（禁止・無制限）を選び、対応する[ルールID](#ルールid) を `klondike_deal` に渡す。どの組み合わせでも、組札の一番上のカードを場札に戻せる。

[共通のカードID](architecture.md) の通常札52枚を使う。C++版と同じ配札を再現できるよう、入力の先頭から左の列を順に完成させる。左端には1枚、次の列には2枚と配り、右端には7枚を配る。各列は最後に配った1枚だけを表にする。残る24枚は入力順に山札の底から積み、入力の末尾を最初に引く。捨て札と4スートの組札は空で始める。

## ルールID

| ID | Cの定数名 | ゲーム | めくり枚数 | 再配布 |
| --- | --- | --- | ---: | --- |
| `0x01` | `GOPC_RULE_KLONDIKE_DRAW1_NO_REDEAL` | クロンダイク | 1枚 | 禁止 |
| `0x02` | `GOPC_RULE_KLONDIKE_DRAW1_UNLIMITED_REDEAL` | クロンダイク | 1枚 | 無制限 |
| `0x03` | `GOPC_RULE_KLONDIKE_DRAW3_NO_REDEAL` | クロンダイク | 3枚 | 禁止 |
| `0x04` | `GOPC_RULE_KLONDIKE_DRAW3_UNLIMITED_REDEAL` | クロンダイク | 3枚 | 無制限 |

## 初期局面の生成

```c
bool klondike_deal(const uint8_t *deck, size_t count, uint8_t rule,
                   klondike_state *out_state);
```

`deck` は配る順に並んだカードID列、`count` はその要素数とする。[共通のシャッフル関数](architecture.md#シャッフル済みデッキの生成) のうち `gopc_shuffle_no_joker` が作った52枚のデッキも、配札を再現するために保存したID列も渡せる。

`count` が52、IDが `0`〜`51` の各1枚、`rule` がクロンダイクの4種類のいずれかであれば、入力順に配る。完成した55バイトの局面を `out_state` に書き込み、`true` を返す。ルールの値はそのまま格納し、ジョーカー2枚の位置はゲーム外（`GOPC_POSITION_OUTSIDE`）とする。同じカード列とルールからは、常に同じ初期局面が得られる。

入力条件を満たさない場合やポインタが `NULL` の場合は `false` を返す。失敗時に出力先への書き込みは行わない。

### 配札例

カードIDを `0` から `51` まで昇順に並べ、3枚めくり・再配布禁止（`GOPC_RULE_KLONDIKE_DRAW3_NO_REDEAL`）で配る。各列を底から読むと次の配置になる。

| 列番号（左から） | 裏向きのカードID（底から順） | 先端の表向きのカードID |
| ---: | --- | ---: |
| 0 | なし | 0（♠A） |
| 1 | 1 | 2 |
| 2 | 3〜4 | 5 |
| 3 | 6〜8 | 9 |
| 4 | 10〜13 | 14 |
| 5 | 15〜19 | 20 |
| 6 | 21〜26 | 27（♦7） |

山札は底から `28`〜`51` の24枚で、捨て札と各スートの組札は空。最初の `klondike_do_draw` で `51 → 50 → 49` の順にめくると、山札は21枚になり、捨て札の一番上は `49`（♥K）になる。

## カードごとの位置

各カードの位置は1バイトで表す。場札の列番号を左から `c = 0〜6`、山や列の底から数えた順番を `i = 0, 1, …` とする。

| 置き場所 | 位置の値（案） | 復元方法 |
| --- | --- | --- |
| 山札 | `0x00 + i` | 裏向き。最大24枚で、最大の `i` が次に引く札 |
| 捨て札 | `0x20 + i` | 表向き。最大24枚で、最大の `i` が使える札 |
| 場札・裏向き | `0x40 + 8 × c + i` | 初期配置で列 `c` の裏札は `c` 枚。底からの順番を保存する（`0 ≤ i < c`） |
| 場札・表向き | `0x80 + c` | 同じ列の表札を、裏札の上にランクの大きい順に重ねる |
| 組札 | `0x90` | カードIDからスートとランクを読み、スートごとにAから順に重ねる |
| ゲーム外 | `GOPC_POSITION_OUTSIDE`（`0xFF`） | ジョーカー2枚（ID `52`・`53`）に使う |

各列の表札は赤黒交互で、底側から先端へランクが1ずつ下がる。同じランクが同じ列に2枚並ぶことはないため、表札は列番号だけで順序が決まる。例えば左端の列に ♠7、♥6、♣5 がある場合、3枚とも位置は `0x80` で、先端は ♣5 になる。裏札はランク順に並ぶ保証がないため、列と順番の両方を記録する。

## 局面の有効性

`klondike_deal` は通常札52枚とクロンダイクのルールIDを検証し、有効な初期局面を生成する。山札・捨て札・各列の裏札の順番は、それぞれ底の0から欠番なく割り当てる。組札は各スートでAから連続する。

有効な局面で `klondike_can_*` が真になる手を、同じ引数で対応する `klondike_do_*` に渡すと、有効な次の局面が得られる。合法手の判定、局面を読む関数、`klondike_is_won` と `klondike_is_lost` は、この有効性を前提とする。

## 局面を読む関数

次の関数は、有効なクロンダイクの局面を指す `state` を受け取り、盤面の表示や移動元の選択に使う値を返す。

```c
uint8_t klondike_stock_count(const klondike_state *state);
bool klondike_waste_top(const klondike_state *state, uint8_t *out_card_id);
uint8_t klondike_tableau_count(const klondike_state *state, uint8_t column);
bool klondike_tableau_card_at(const klondike_state *state, uint8_t column, uint8_t index,
                              uint8_t *out_card_id, bool *out_face_up);
bool klondike_foundation_top(const klondike_state *state, uint8_t suit, uint8_t *out_card_id);
```

| 関数 | 読み取る内容 |
| --- | --- |
| `klondike_stock_count` | 山札の残り枚数。空なら0。 |
| `klondike_waste_top` | 捨て札の一番上のカードID。3枚めくりでも、今使える1枚が得られる。 |
| `klondike_tableau_count` | 指定した列にある裏札と表札の合計枚数。空列なら0。 |
| `klondike_tableau_card_at` | 指定した列の底を `index = 0` とし、その位置のカードIDと表裏を返す。`out_face_up` は表なら `true`、裏なら `false`。 |
| `klondike_foundation_top` | 指定したスートの組札の一番上のカードID。スート番号は ♠ = 0、♥ = 1、♣ = 2、♦ = 3。 |

列番号は左から `0`〜`6`。場札の列は `index = 0` から枚数の一つ手前まで順に読むと、底から先端まで表示できる。範囲外の列番号に対して `klondike_tableau_count` は0を返す。

カードを読む3関数は、取得できれば出力先に書き込んで `true` を返す。対象が空、列・添字・スートが範囲外、または必要な出力ポインタが `NULL` の場合は `false` を返し、出力先への書き込みは行わない。

## カードIDから位置を調べる

```c
bool klondike_get_position(const klondike_state *state, uint8_t card_id,
                           klondike_position *out_position);
```

[共通の戻り値と位置構造体](architecture.md#カードidから位置を調べる)に従う。

| 場所 | `kind` | 取得する項目 |
| --- | --- | --- |
| 山札 | `GOPC_KLONDIKE_STOCK` | `index` |
| 捨て札 | `GOPC_KLONDIKE_WASTE` | `index` |
| 場札 | `GOPC_KLONDIKE_TABLEAU` | `column`、裏札を含む `index`、表向きなら `face_up = true` |
| 組札 | `GOPC_KLONDIKE_FOUNDATION` | `suit`、Aを0とする `index` |

表札の `index` は、同じ列の裏札の枚数と、その札よりランクの大きい表札の枚数の合計になる。例えば裏札2枚の上に♠7・♥6・♣5があれば、♥6は `index = 3`、`face_up = true` となる。

## 合法手

一手を適用すると、新しい局面を返す。

| 一手 | 条件と結果 |
| --- | --- |
| 山札をめくる | 山札が1枚以上あるとき、設定枚数を上から順に1枚ずつ表にし、捨て札に重ねる。山札が設定枚数より少なければ残りをすべてめくる。最後にめくった札が捨て札の一番上になる。 |
| 山札を再配布する | 再配布が許可され、山札が空で捨て札が1枚以上あるとき、捨て札全体を裏返して山札にする。捨て札の底にあった札が次に引く札になる。 |
| 組札に置く | 捨て札の一番上か、場札の先端の表札を1枚移す。同スートのAから始め、以降は直前の札よりランクが1つ大きい札だけを置ける。 |
| 場札に移す | 捨て札または組札の一番上の1枚、あるいは別の列の表札を選び、その札から先端までをまとめて移す。移動先の先端は表向きで、選んだ札と異なる色かつランクが1つ大きいこと。空列にはK、またはKで始まる列を置ける。 |

場札から組札または別の列へ移した結果、移動元の列の先端に裏札が出たら、同じ一手の中でその1枚を自動的に表にする。

## 操作関数

各行の `can` と `do` は、表の引数を左から同じ順序で受け取る。`can` の戻り値は `bool`。同じ引数で `can` が真になることを `do` の前提とし、`do` は操作後の局面を `klondike_state` 型の値として返す。

| 操作 | 合法手の判定 | 一手の適用 | 引数 |
| --- | --- | --- | --- |
| 山札をめくる | `klondike_can_draw` | `klondike_do_draw` | `state` |
| 捨て札を山札に戻す | `klondike_can_redeal` | `klondike_do_redeal` | `state` |
| 組札に置く | `klondike_can_move_to_foundation` | `klondike_do_move_to_foundation` | `state, card_id` |
| 場札に移す | `klondike_can_move_to_tableau` | `klondike_do_move_to_tableau` | `state, card_id, dest_column` |

- `const klondike_state *state` はクロンダイクの現在の局面を指す。めくり枚数と再配布の可否は、この局面のルール1バイトから読み取る。
- `uint8_t dest_column` は場札の移動先の列番号。左端を `0`、右端を `6` とする。
- `uint8_t card_id` は移す通常札のID（`0〜51`）。移動元はそのカードの位置から、組札の移動先はスートから決まる。場札をまとめて移す場合は、移す並びのうち最もランクが大きい札を指定する。その札から先端までが一緒に移る。

範囲外のカードIDや列番号を渡した場合、または指定した手が「合法手」の条件を満たさない場合、対応する `can` は `false` を返す。

## 全合法手の列挙

`gopc/klondike_moves.h` で `klondike_move_kind` と `klondike_move` を公開する。[列挙と適用の共通仕様](architecture.md#全合法手の列挙)に従う。

```c
size_t klondike_get_legal_moves(const klondike_state *state,
                                klondike_move *out_moves, size_t capacity);
klondike_state klondike_do_move(const klondike_state *state, klondike_move move);
```

| `kind`（列挙順） | 対応する操作 | 手に格納する引数 |
| --- | --- | --- |
| `GOPC_KLONDIKE_MOVE_DRAW` | `draw` | なし |
| `GOPC_KLONDIKE_MOVE_REDEAL` | `redeal` | なし |
| `GOPC_KLONDIKE_MOVE_TO_FOUNDATION` | `move_to_foundation` | `card_id` |
| `GOPC_KLONDIKE_MOVE_TO_TABLEAU` | `move_to_tableau` | `card_id`、`dest_column` |

3枚めくりも1手と数える。場札の移動で露出した裏札はその一手の中で表にする。勝利直後は4枚のKをそれぞれ7つの空列に戻せるので、合計28手を列挙する。

## 勝利と敗北の判定

| 判定関数 | `true` を返す条件 |
| --- | --- |
| `bool klondike_is_won(const klondike_state *state)` | 通常札52枚すべてが組札にある。 |
| `bool klondike_is_lost(const klondike_state *state)` | 未勝利で、現在の局面でも、山札をめくる操作と許可された再配布だけで到達できるどの局面でも、組札または場札に移せる札がない。 |

敗北判定は次の順に行う。調べる局面は一時的なコピーとし、呼び出し元の局面を保つ。

1. 勝利していれば `false` を返す。
2. 現在の局面で組札または場札に移せる手が1つでもあれば `false` を返す。組札から場札へ戻す手も含む。
3. 山札があれば設定枚数を一手でめくる。山札が空なら、可能な場合だけ再配布する。どちらもできなければ `true` を返す。
4. 判定中にすでに調べた局面に戻ったら `true` を返す。それ以外は手順2に戻る。

例えば3枚めくりで、次の3枚のうち3枚目を組札に置けるなら、現在は何も移せなくても敗北判定は `false` になる。両方の判定が `false` なら対局は継続する。そこからの勝利可能性を調べるには、場札や組札を動かした先も探索する必要がある。

## 終局判定後の操作

`can` は常に現在の配置とルールで手の可否を判定する。例えば勝利した局面では、各スートの組札の一番上がKで場札は全列が空なので、どのKでも空列へ戻せる。その一手を適用した新しい局面では `klondike_is_won` は `false` になり、Kを組札に戻すと再び `true` になる。

敗北と判定した局面でも、山札めくりや再配布の条件を満たす場合は、その操作を行える。
