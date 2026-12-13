# アーキテクチャ

> [ゲーム別の局面型](#ゲーム別の局面型)と[全合法手の列挙](#全合法手の列挙)は採用済み・未実装。各ゲームの設計書は移行後のAPIを示す。現在の公開APIと使用例は [README](../README.md) を参照。

## 採用するC規格

公開APIとライブラリの実装には C11（ISO/IEC 9899:2011）を採用する。

## 公開ヘッダー

| インクルード名 | 公開する型・定数・関数 |
| --- | --- |
| `gopc/card.h` | 全54枚の[カードID定数](#カードidの公開定数)と無効なカードID `GOPC_CARD_INVALID` |
| `gopc/state.h` | ゲーム共通の局面型 `gopc_state` とゲーム外の位置 `GOPC_POSITION_OUTSIDE` |
| `gopc/shuffle.h` | 乱数関数型 `gopc_random_below` と、ジョーカーの枚数別のシャッフル関数 |
| `gopc/klondike.h` | クロンダイクの[ルールID](klondike.md#ルールid)、配札、局面の参照、合法手の判定と適用、勝敗判定の関数 |
| `gopc/freecell.h` | フリーセルのルールID、配札、局面の参照、合法手の判定と適用、勝敗判定の関数 |

各ゲームの基本ヘッダー `gopc/<ゲーム名>.h` は `gopc/state.h` を読み込み、ゲーム別の局面型と個々の操作を公開する。全合法手を列挙する場合は `gopc/<ゲーム名>_moves.h` を読み込む。このヘッダーから同じゲームの基本ヘッダーを読み込む。

## 局面の基本構造

全ゲームの局面の記憶形式を、55バイトの構造体 `gopc_state` として `gopc/state.h` で公開する。

```c
#include <stdint.h>

typedef struct gopc_state {
    uint8_t position[54];
    uint8_t rule;
} gopc_state;
```

先頭の54バイトはカードIDを添字とする位置情報。位置の値はゲームごとの定義に従う。末尾の1バイト（オフセット54）はゲームと適用するルールを識別する。

### ゲーム別の局面型

各ゲームは `gopc_state base` だけを持つ独立した構造体 `<ゲーム名>_state` を公開する。例えば `gopc/klondike.h` では次のように定義する。

```c
typedef struct klondike_state {
    gopc_state base;
} klondike_state;

_Static_assert(sizeof(klondike_state) == 55, "klondike_state must be 55 bytes");
```

全ゲームでサイズをコンパイル時に検証する。構造体の先頭にある `base` は従来と同じ55バイトを保持する。ゲームごとに構造体のタグが異なるため、例えば `freecell_state *` を `klondike_can_draw` に渡すとコンパイラが型の不一致を診断できる。

| 用途 | 移行後の型・参照方法 |
| --- | --- |
| `deal` の出力先 | `<ゲーム名>_state *out_state` |
| 位置参照、`can`、`do`、勝敗判定、列挙の入力 | `const <ゲーム名>_state *state` |
| 個別の `do` と `do_move` の戻り値 | `<ゲーム名>_state` の値 |
| 局面の値から位置・ルールを直接参照 | `state.base.position[card_id]`、`state.base.rule` |
| ゲーム共通の処理に局面を渡す | 値からは `&state.base`、ポインタからは `&state->base` |

既存の呼び出し側では変数の型を変更し、再コンパイルする。例えば `gopc_state state;` を `freecell_state state;` に変更すれば、`freecell_deal` や `freecell_get_position` には引き続き `&state` を渡せる。保存済みの局面を読み込むときはルールIDとカード配置を確認し、対応するゲームの `base` に復元する。

### ゲーム外の位置と無効なカードID

| 定数 | 値 | 用途 |
| --- | --- | --- |
| `GOPC_POSITION_OUTSIDE` | `0xFF` | 配札に使わない札の `position[card_id]` に格納する。例えばフリーセルのジョーカー2枚が該当する。 |
| `GOPC_CARD_INVALID` | `0xFF` | カードIDを返す内部検索で札が見つからない場合などに使う。`position` の添字には使えない。 |

プレイ中に取り除いた札には各ゲームの除去済みの位置を使う。カードIDを出力引数で返す公開関数は、取得に失敗すると `false` を返し、出力先を変更しない。

## 局面の有効性

各ゲームの初期化関数は入力を検証し、成功時に有効な局面を生成する。有効な局面に合法手を適用すると、次の局面も有効になる。

合法手の判定、局面の参照、勝敗判定は、対象ゲームの有効な局面を前提とし、局面全体の再検証を省く。公開フィールドを直接書き換えた場合は、呼び出し側がルールIDとカード配置の整合性を保証する。

## カードIDから位置を調べる

各ゲームの公開ヘッダーにある `<ゲーム名>_get_position` は、カードIDからその札がある場所と並び順を取得する。裏札や山の途中の札も対象にする。逆に、既存の `tableau_card_at` などは場所からカードIDを取得する。

例えば[フリーセル](freecell.md#カードidから位置を調べる)では次の関数を使う。

```c
bool freecell_get_position(const freecell_state *state, uint8_t card_id,
                           freecell_position *out_position);
```

位置の復元には同じ列のほかの札が必要な場合があるため、ゲーム別の局面全体を渡す。結果は呼び出し側の位置構造体に書き込む。

### 戻り値

- 配札に使った札であれば、位置を書き込んで `true` を返す。プレイ中に取り除いた札も成功とし、そのゲームの除去済みを表す定数を `kind` に設定する。
- カードIDが54以上の場合、ゲーム外の札（位置が `GOPC_POSITION_OUTSIDE`）を指定した場合、または `state` か `out_position` が `NULL` の場合は `false` を返す。失敗時は出力先を変更しない。
- `state` が指す局面は対象ゲームの有効な局面を前提とする。札を動かせるかどうかは引き続き `can` で判定する。

### 位置構造体

ゲームごとに `<ゲーム名>_position` を定義する。`kind` は場所を表す列挙型 `<ゲーム名>_position_kind`。各ゲームの表にある項目を構造体のメンバーとし、`face_up` は `bool`、番号は `uint8_t` とする。成功時にその場所で使わない項目は0または `false` にする。

- 番号はすべて0から数える。`column` は左からの列番号、`row` は上からの行番号、`index` は山や列の底からの順番とする。補充順に数える山札はゲーム別の設計に明記する。
- 場札の列を持つゲームでは、取得した `column` と `index` を同じ局面の `tableau_card_at` に渡すと、元のカードIDが得られる。クロンダイクとユーコンの場札では `face_up` も一致する。ピラミッドと四つ葉のクローバーでは、場札の座標や枠番号を `field_card_at` に渡して同様に確認できる。
- 一手の前後で束の各札の位置を知りたいときは、両方の局面で関数を呼ぶ。直下の札のIDを記録するゲームでは、束の途中の札は `position[card_id]` の値が同じでも列や深さが変わる。

## カードID

54枚のカードに `0` から `53` までの固定IDを割り当てる。IDは、54バイトの位置情報の先頭を `0` とする添字として使う。たとえば先頭の1バイトには、スペードのエースの位置を格納する。

通常札（ID `0`〜`51`）は A、2〜10、J、Q、K のランク順に並べる。各ランクの4枚には ♠、♥、♣、♦ の順に連続したIDを割り当てる。

| ランク | ♠ 黒 | ♥ 赤 | ♣ 黒 | ♦ 赤 |
| --- | ---: | ---: | ---: | ---: |
| A | 0 | 1 | 2 | 3 |
| 2 | 4 | 5 | 6 | 7 |
| K | 48 | 49 | 50 | 51 |

通常札は偶数IDが黒、奇数IDが赤となる。色は `id & 1`（黒 = `0`、赤 = `1`）、スートは `id % 4`（表の左から `0`〜`3`）、ランクは整数除算で `id / 4 + 1`（A = `1`、K = `13`）で求める。

ID `52` はジョーカー、`53` は追加のジョーカーとする。どちらも通常札の色・スート・ランク判定の対象外とする。

### カードIDの公開定数

`gopc/card.h` は全54枚のカードIDを `#define` で公開する。通常札の定数名は `GOPC_CARD_<スート>_<ランク>` とする。

## シャッフル済みデッキの生成

ジョーカーの枚数ごとに共通関数を用意する。それぞれ、呼び出し側が用意した配列 `out_deck` に、対象の全カードを各1枚、配札に使う順番で書き込む。

```c
typedef uint32_t (*gopc_random_below)(void *rng_context, uint32_t upper_bound);

void gopc_shuffle_no_joker(uint8_t out_deck[52], gopc_random_below random_below, void *rng_context);
void gopc_shuffle_one_joker(uint8_t out_deck[53], gopc_random_below random_below, void *rng_context);
void gopc_shuffle_two_jokers(uint8_t out_deck[54], gopc_random_below random_below, void *rng_context);
```

| 関数 | 出力枚数 | 含むカードID |
| --- | ---: | --- |
| `gopc_shuffle_no_joker` | 52 | 通常札 `0`〜`51` |
| `gopc_shuffle_one_joker` | 53 | 通常札とジョーカー `52` |
| `gopc_shuffle_two_jokers` | 54 | 通常札とジョーカー `52`・`53` |

呼び出し側は出力配列、乱数関数、乱数関数に渡す引数 `rng_context` を指定する。シャッフル関数は乱数が必要になるたびに、受け取ったポインタをそのまま `random_below(rng_context, upper_bound)` の第1引数に渡す。乱数関数は `0` 以上 `upper_bound` 未満の整数を一様に返す。乱数関数が第1引数を使わない場合は `NULL` を指定できる。

カードIDを昇順に並べ、末尾から順に、まだ確定していない範囲から一様に選んだカードと交換する（Fisher–Yates 法）。乱数を使うのはデッキを作る段階だけとする。

`gopc_shuffle_no_joker` の出力は、そのまま [クロンダイクの配札関数](klondike.md#初期局面の生成) または[フリーセルの配札関数](freecell.md#公開api)に渡せる。

## 一手の判定と適用

各ゲームの一手を `can_<操作名>` と `do_<操作名>` の組で表す。両方に同じ局面と、その手に必要な引数（対象カードや移動先など）を渡す。

- `can_<操作名>` は、その局面で指定した手が合法なら `true`、それ以外なら `false` を返す。
- `do_<操作名>` は、指定した合法手を適用した新しい局面を返す。元の局面は別の手を試すときにも使える。

例えばクロンダイクの1枚めくりでは、ゲーム名を接頭辞にした `klondike_can_draw` で山札から引けるかを判定し、`klondike_do_draw` で山札の一番上の1枚を捨て札に移した局面を得る。

## 全合法手の列挙

各ゲームの `gopc/<ゲーム名>_moves.h` で一手の型、`get_legal_moves`、`do_move` を公開する。実装は `src/<ゲーム名>_moves.c` に分け、基本APIの `can_*` と `do_*` を利用する。基本APIから列挙処理への依存は持たせず、列挙を使わないアプリではそのオブジェクトをリンクせずに済む構成にする。

### 一手の表現

一手は構造体 `<ゲーム名>_move` で表す。先頭のメンバー `kind` は操作の種類を示す列挙型 `<ゲーム名>_move_kind` とする。続いて、ゲーム別の表に挙げた引数を初出順に1つずつ持つ。カードID、列番号、枚数はいずれも `uint8_t` とする。配列は構造体内に保持し、局面や一時バッファへのポインタは持たない。列挙時に使わないカードIDには `GOPC_CARD_INVALID`、未使用の列番号や枚数には0を入れる。

例えばクロンダイクでは次の型と関数を使う。

```c
typedef enum klondike_move_kind {
    GOPC_KLONDIKE_MOVE_DRAW,
    GOPC_KLONDIKE_MOVE_REDEAL,
    GOPC_KLONDIKE_MOVE_TO_FOUNDATION,
    GOPC_KLONDIKE_MOVE_TO_TABLEAU
} klondike_move_kind;

typedef struct klondike_move {
    klondike_move_kind kind;
    uint8_t card_id;
    uint8_t dest_column;
} klondike_move;

size_t klondike_get_legal_moves(const klondike_state *state,
                                klondike_move *out_moves, size_t capacity);
klondike_state klondike_do_move(const klondike_state *state, klondike_move move);
```

### 列挙の範囲と順序

- 対象は今の局面で直ちに実行できる一手。対応する `do_*` を持つ `can_*` が真になる操作と引数の組を1件ずつ返す。自動で起きる反転や補充はその一手に含める。
- 移動先の列が違えば別の手とする。空列どうしの対称性や往復可能な手を理由に省略しない。同じ札の組を選ぶ順序だけが異なる場合は1件にまとめる。
- ゲーム別の表の上から順に列挙する。同じ種類の手は表に示した引数を左から比較し、数値の昇順に並べる。複数枚の除去順は各ゲームで定める。
- 勝敗判定による打ち切りは行わない。勝利後の組札からの移動や、敗北判定後のドローも `can_*` が真なら含める。勝敗は `is_won` と `is_lost` で確認する。

### 件数と出力配列

`state` は対象ゲームの有効な局面を指す。戻り値は常に合法手の総数 `N`。呼び出し側が配列を用意し、`capacity` に書き込める要素数を渡す。ライブラリ内で動的メモリ確保は行わない。

| 条件 | 書き込む内容 |
| --- | --- |
| `out_moves == NULL` または `capacity == 0` | 書き込みなし。件数だけを取得できる |
| `capacity < N` で出力先がある | 先頭の `capacity` 件 |
| `capacity >= N` で出力先がある | 全 `N` 件。残りの要素は変更しない |

例えば[フリーセルの配札例](freecell.md#全合法手の列挙)では `freecell_get_legal_moves(&state, NULL, 0)` で9が返る。容量4の配列を渡した場合も戻り値は9で、読めるのは `out_moves[0]` から `out_moves[3]` まで。同じ局面で容量を増やして再取得しても先頭4件は一致する。

### 列挙した手の適用

`do_move` は、渡された局面で合法な手を値で受け取り、`kind` に対応する個別の `do_*` と同じ次の局面を返す。例えば `GOPC_KLONDIKE_MOVE_TO_TABLEAU` は `klondike_do_move_to_tableau(state, move.card_id, move.dest_column)` に対応する。元の局面は変わらない。局面が変わったら再列挙するか、個別の `can_*` で合法性を確認する。

### 実装時の確認項目

- 各ゲームで `sizeof(<ゲーム名>_state) == 55` を確認し、移行前と同じデッキ・ルール・手順で `base` の55バイトが一致することを確かめる。
- 個別の `can_*` で調べた合法手と列挙結果を比較し、漏れと重複がないことを確認する。各手について `do_move` と個別の `do_*` の結果を比較する。
- 合法手が0件の局面、件数のみの取得、容量0・不足・一致・余剰を試し、総数、書き込んだ範囲、列挙順、元の局面が変わらないことを確認する。

## ゲーム別の設計

| ゲーム | 公開ヘッダー | 操作の特徴 |
| --- | --- | --- |
| [クロンダイク](klondike.md) | `gopc/klondike.h` | 1枚／3枚めくり、再配布禁止／無制限 |
| [フリーセル](freecell.md) | `gopc/freecell.h` | 4つの空きセルを使った場札の移動 |
| [ゴルフ](golf.md) | `gopc/golf.h` | AとKの循環、ジョーカー0〜2枚 |
| [ピラミッド](pyramid.md) | `gopc/pyramid.h` | 露出した札の除去、ジョーカー2枚 |
| [カルキュレーション](calculation.md) | `gopc/calculation.h` | 組札ごとに異なるランクの進み方 |
| [ユーコン](yukon.md) | `gopc/yukon.h` | 並びが不揃いな束の移動、裏札の手動反転 |
| [キャンフィールド](canfield.md) | `gopc/canfield.h` | 組札の開始ランク、予備札からの補充 |
| [包囲された城](beleaguered_castle.md) | `gopc/beleaguered_castle.h` | 場札8列の先端から1枚ずつ移動 |
| [四つ葉のクローバー](four_leaf_clover.md) | `gopc/four_leaf_clover.h` | 同じスートで合計15またはJ・Q・Kを除去 |
| [シンプルサイモン](simple_simon.md) | `gopc/simple_simon.h` | 同じスートのK〜Aを13枚まとめて組札へ移動 |

### ゲーム別APIの読み方

各設計書では基本ヘッダーのファイル名から拡張子を除いた名前を関数の接頭辞に使う。例えば `golf.h` の `draw(state)` は `golf_can_draw(state)` と `golf_do_draw(state)` の組を表す。参照関数と勝敗判定には同じ接頭辞だけを付ける。

- 初期化は `bool <ゲーム名>_deal(const uint8_t *deck, size_t count, uint8_t rule, <ゲーム名>_state *out_state)` とする。デッキの枚数、カードの種類と重複、ルールID、ポインタを検証し、成功時だけ初期局面を書き込む。
- `state` は有効な局面を指す `const <ゲーム名>_state *`。カードID、列、枠、深さ、スートは `uint8_t` で、番号は0から数える。場札の列は左から、列内は底から先端へ数える。使用しないカードの位置は `GOPC_POSITION_OUTSIDE` とする。
- `can` は範囲外の指定や違法手に `false` を返す。`do` には同じ引数で `can` が真になる手を渡し、次の `<ゲーム名>_state` を値で受け取る。移動元はカードIDから求める。山札から引く札は局面から一意に決まるため、`draw` にカードIDは渡さない。
- 枚数は `uint8_t` で返し、範囲外の列は0枚とする。カードを取得する関数は末尾の `uint8_t *out_id` にIDを書き、`true` を返す。空き、範囲外、出力先が `NULL` の場合は `false` を返し、出力先を変更しない。
- `is_won(state)` と `is_lost(state)` は `bool` を返す。勝利時は必ず `is_lost` が偽になる。敗北判定は各ゲームに記載した手詰まりの条件に従う。
