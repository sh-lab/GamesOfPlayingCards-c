# GamesOfPlayingCards-c

A compact, pure C library for solitaire games, with immutable game states and a focus on small binaries.

トランプのソリティアのルールを純粋なCで実装するプロジェクトです。現在は設計段階です。

## 設計方針

- **局面を値として扱う。** 現在の局面と合法な一手を与えると、関数は次の局面を返します。元の局面はそのまま使えるので、同じ場面から別の手を試せます。
- **使うゲームだけを組み込めるようにする。** たとえばGolfだけを使うアプリには、FreeCellのルールをリンクせずに済む構成を目指します。
- **最終バイナリのサイズを測る。** 同じビルド条件で、ゲームを1つ組み込んだときと、もう1つ加えたときのファイルサイズを比べます。

## 関連プロジェクト

- [GamesOfPlayingCards](https://github.com/sh-lab/GamesOfPlayingCards)（C#版）
- [GamesOfPlayingCards-cpp](https://github.com/sh-lab/GamesOfPlayingCards-cpp)（C++版）
