# GamesOfPlayingCards-c

A compact, pure C library for solitaire games, with immutable game states and a focus on small binaries.

トランプのソリティアのルールを扱うC11静的ライブラリです。クロンダイク、フリーセル、ゴルフ、ピラミッド、カルキュレーション、ユーコン、キャンフィールド、包囲された城、四つ葉のクローバー、シンプルサイモンの10種類に対応しています。[ゲーム別の設計](doc/architecture.md#ゲーム別の設計)に各ゲームの公開ヘッダー、配札方法、合法手をまとめています。

## ビルドとテスト

CMake 3.20 以上を推奨します。最低対応バージョンは 3.16 です。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`ctest --test-dir` は CMake 3.20 で追加されました。3.16〜3.19 では、最後のコマンドの代わりにビルドディレクトリ内で `ctest` を実行します。

```sh
(cd build && ctest --output-on-failure)
```

ライブラリだけをビルドする場合は、最初のコマンドに `-DBUILD_TESTING=OFF` を追加します。CMakeのリンク対象は `gopc` です。

## 使い方

[`gopc/shuffle.h`](include/gopc/shuffle.h) の `gopc_shuffle_no_joker` と呼び出し側の乱数関数で52枚のデッキを作るか、保存したカードID列を用意します。[`klondike_deal`](doc/klondike.md#初期局面の生成) にデッキとルールIDを渡し、成功したら `klondike_can_*` で手の可否を確認して、対応する `klondike_do_*` から次の局面を取得します。元の局面は変わりません。

[フリーセル](doc/freecell.md) では `gopc/freecell.h` をインクルードし、同じ形式のデッキを `freecell_deal(deck, 52, GOPC_RULE_FREECELL_STANDARD, &state)` に渡します。例えば列3へ札を移すには、`freecell_can_move_to_tableau(&state, card_id, 3)` が真のときに `freecell_do_move_to_tableau(&state, card_id, 3)` を呼び、戻り値を次の局面として使います。

## 設計方針

- **局面を値として扱う。** 現在の局面と合法な一手を与えると、関数は次の局面を返します。元の局面はそのまま使えるので、同じ場面から別の手を試せます。
- **使うゲームだけを組み込めるようにする。** たとえばGolfだけを使うアプリには、FreeCellのルールをリンクせずに済む構成を目指します。
- **最終バイナリのサイズを測る。** 同じビルド条件で、ゲームを1つ組み込んだときと、もう1つ加えたときのファイルサイズを比べます。

## 関連プロジェクト

- [GamesOfPlayingCards](https://github.com/sh-lab/GamesOfPlayingCards)（C#版）
- [GamesOfPlayingCards-cpp](https://github.com/sh-lab/GamesOfPlayingCards-cpp)（C++版）
