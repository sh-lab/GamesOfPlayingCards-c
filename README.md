# GamesOfPlayingCards-c

A C11 library for 10 solitaire games, with 55-byte game states and no dynamic memory allocation.

クロンダイクやフリーセルなど、10種類のソリティアのルールを扱うC11静的ライブラリです。配札、カードの位置の取得、合法手の判定と適用、勝敗判定を提供します。画面描画や入力処理はアプリ側で行います。

- **1局面は55バイト。** 各ゲームの局面型（例：`freecell_state`）は、共通の [`gopc_state`](include/gopc/state.h) を `base` に持ちます。54枚分の位置情報と1バイトのルールIDからなる記憶形式は共通ですが、異なるゲームの局面型は区別されます。
- **一手ごとに新しい局面を返します。** 元の局面を残せるので、手を戻したり、同じ局面から複数の手を試したりできます。
- **動的メモリ確保は不要です。** 局面やデッキには呼び出し側が用意した領域を使います。
- **ゲームごとに実装を分けています。** 静的リンク時に必要なゲームだけを取り込めるため、アプリのバイナリサイズを抑えられます。

## 対応ゲーム

ゲーム名から配札方法、合法手、勝敗判定をまとめた設計書を参照できます。

| ゲーム | デッキ | ルールの特徴 | 公開ヘッダー |
| --- | ---: | --- | --- |
| [クロンダイク](doc/klondike.md) | 52枚 | 1枚／3枚めくりと再配布禁止／無制限の4通り | [`gopc/klondike.h`](include/gopc/klondike.h) |
| [フリーセル](doc/freecell.md) | 52枚 | 4つのセルと空列を使って場札を移動 | [`gopc/freecell.h`](include/gopc/freecell.h) |
| [ゴルフ](doc/golf.md) | 52〜54枚 | AとKの循環の有無を選択。ジョーカーは最大2枚 | [`gopc/golf.h`](include/gopc/golf.h) |
| [ピラミッド](doc/pyramid.md) | 54枚 | Kは1枚で、ほかの札は合計13のペアで除去。ジョーカー2枚を使用 | [`gopc/pyramid.h`](include/gopc/pyramid.h) |
| [カルキュレーション](doc/calculation.md) | 52枚 | 組札ごとにランクを1、2、3、4ずつ進める | [`gopc/calculation.h`](include/gopc/calculation.h) |
| [ユーコン](doc/yukon.md) | 52枚 | 選んだ表札から列の先端までを、並び順にかかわらずまとめて移動 | [`gopc/yukon.h`](include/gopc/yukon.h) |
| [キャンフィールド](doc/canfield.md) | 52枚 | 最初の組札で開始ランクが決まり、空列には予備札を自動補充 | [`gopc/canfield.h`](include/gopc/canfield.h) |
| [包囲された城](doc/beleaguered_castle.md) | 52枚 | 4枚のAを組札に置き、場札8列の先端から1枚ずつ移動 | [`gopc/beleaguered_castle.h`](include/gopc/beleaguered_castle.h) |
| [四つ葉のクローバー](doc/four_leaf_clover.md) | 48枚 | 10を除き、同じスートで合計15の数札またはJ・Q・Kを除去 | [`gopc/four_leaf_clover.h`](include/gopc/four_leaf_clover.h) |
| [シンプルサイモン](doc/simple_simon.md) | 52枚 | 同じスートのKからAまでを揃えて13枚まとめて組札へ移動 | [`gopc/simple_simon.h`](include/gopc/simple_simon.h) |

## ビルドとテスト

C11対応のコンパイラとCMakeが必要です。**CMake 3.20以上を推奨**します。最低対応バージョンは3.16です。

リポジトリのルートで実行します。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

CMake 3.16〜3.19では、最後のコマンドを `(cd build && ctest --output-on-failure)` に置き換えてください。ライブラリだけをビルドする場合は、最初のコマンドに `-DBUILD_TESTING=OFF` を追加します。

## 使用例

フリーセルで、列2の♠6を列3の♦7に重ね、移動後の位置をカードIDから取得します。毎回同じ配札になるように、カードIDを昇順に並べたデッキを使います。列番号と列の底からの位置はどちらも0から数えます。

```c
#include <stdio.h>
#include "gopc/card.h"
#include "gopc/freecell.h"

int main(void)
{
    uint8_t deck[52];
    for (uint8_t i = 0; i < 52; ++i)
        deck[i] = i;

    freecell_state state;
    if (!freecell_deal(deck, 52, GOPC_RULE_FREECELL_STANDARD, &state))
        return 1;

    const uint8_t card = GOPC_CARD_SPADE_6;
    if (!freecell_can_move_to_tableau(&state, card, 3))
        return 1;

    freecell_state next = freecell_do_move_to_tableau(&state, card, 3);
    freecell_position pos;
    if (!freecell_get_position(&next, card, &pos) || pos.kind != GOPC_FREECELL_TABLEAU)
        return 1;

    printf("column=%d, index=%d\n", pos.column, pos.index);
    return 0;
}
```

macOSやLinuxで上のコードを `main.c` として保存し、ビルド済みのライブラリとリンクして実行すると、`column=3, index=7` と表示されます。

```sh
cc -std=c11 -Iinclude main.c build/libgopc.a -o example
./example
```

### CMakeプロジェクトに組み込む

アプリのプロジェクト直下に `GamesOfPlayingCards-c` を配置した場合は、アプリのターゲットに `gopc` をリンクします。公開ヘッダーの検索パスも自動で設定されます。

```cmake
add_subdirectory(GamesOfPlayingCards-c)
add_executable(example main.c)
target_link_libraries(example PRIVATE gopc)
```

## APIの基本

各ゲームの関数名には `freecell_` や `klondike_` などの接頭辞が付きます。

| 操作 | 関数 | 使い方 |
| --- | --- | --- |
| 配札 | `deal` | デッキとルールIDを検証し、成功したときだけ初期局面を書き込む |
| 位置の取得 | `get_position` | カードIDから場所の種類と、列・深さ・表裏などを取得する |
| 盤面の参照 | `tableau_card_at`、`field_card_at` など | 列と深さ、または場の座標や枠番号からカードIDを取得する |
| 合法手の判定 | `can_*` | 指定した手が合法なら `true` を返す |
| 全合法手の列挙 | `get_legal_moves` | 決まった順序で呼び出し側の配列に書き込み、容量にかかわらず合法手の総数を返す |
| 列挙した手の適用 | `do_move` | ゲーム別の一手の構造体を渡して、次の局面を受け取る |
| 一手の適用 | `do_*` | 対応する `can_*` が `true` を返した局面と引数を渡し、次の局面を受け取る |
| 勝敗判定 | `is_won`、`is_lost` | 勝利または各ゲームで定めた手詰まりを判定する |

列挙には `gopc/<ゲーム名>_moves.h` を使います。例えば `gopc/freecell_moves.h` を読み込むと、上の使用例の配札直後に次のように取得できます。

```c
size_t total = freecell_get_legal_moves(&state, NULL, 0);  /* 9件 */
freecell_move moves[4];
freecell_get_legal_moves(&state, moves, 4);  /* 先頭4件。戻り値は同じ9 */
```

`out_moves` が `NULL` または容量が0なら書き込みません。勝敗判定では打ち切らず、異なる空列への移動も別の手として返します。

### カードIDとシャッフル

[`gopc/card.h`](include/gopc/card.h) は全54枚のカードIDを定義しています。通常札は♠Aの `0` から♦Kの `51` まで、ジョーカーは `52` と `53` です。通常札の色・スート・ランクはそれぞれ `gopc_card_color`、`gopc_card_suit`、`gopc_card_rank` で取得できます。

ランダムに配る場合は、[`gopc/shuffle.h`](include/gopc/shuffle.h) の `gopc_shuffle_no_joker`、`gopc_shuffle_one_joker`、`gopc_shuffle_two_jokers` から、ジョーカーの枚数に合う関数を使います。呼び出し側で、`0` 以上 `upper_bound` 未満の整数を一様に返す乱数関数と、その関数に渡す引数を用意します。四つ葉のクローバーでは、シャッフルした通常札52枚から10を4枚除いて配札します。

局面の表現や各関数の前提条件は[アーキテクチャ](doc/architecture.md)を参照してください。

## 関連プロジェクト

- [GamesOfPlayingCards](https://github.com/sh-lab/GamesOfPlayingCards)（C#版）
- [GamesOfPlayingCards-cpp](https://github.com/sh-lab/GamesOfPlayingCards-cpp)（C++版）

## ライセンス

[MIT License](LICENSE) © 2026 sh-lab
