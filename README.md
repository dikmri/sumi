# 墨 / Sumi

C++20 + GTK4 で作った、ローカル優先のメモ帳。題は最初の行、本文は UTF-8 の
プレーンテキスト 1 ファイル。0.5 秒の debounce で自動保存する。

![main window](docs/sumi-light.png)

## 特徴

- 左にノート一覧、中央に紙。検索は本文全体（ASCII は大文字小文字を無視）
- 500 ms の自動保存。切替・終了時は即時 flush
- 一時ファイル + rename の原子的な書き込み
- 明暗の配色、集中モード（F9）、キーボード操作
- 1 メモ 1 ファイルなので、壊れても他のメモに影響しない
- C++ 側は GTK の C API を RAII で包む。所有権は `docs/RULES.md` の 12 規約

## ビルド

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/sumi
```

必要なもの: C++20 コンパイラ、CMake 3.20+、GTK4 4.12+、pkg-config。

## テスト

```bash
ctest --test-dir build --output-on-failure
```

ASan/UBSan:

```bash
cmake -S . -B build-asan -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```

## 保存場所

`$SUMI_DATA_DIR`、未設定なら `$XDG_DATA_HOME/sumi`（通常 `~/.local/share/sumi`）。
1 メモ = `<id>.md`。ファイル名は `[A-Za-z0-9_-]` のみ。

## 環境変数（スクリーンショット・計測用）

| 変数 | 意味 |
|---|---|
| `SUMI_DATA_DIR` | メモのディレクトリ |
| `SUMI_DARK=1` | 暗い配色で起動 |
| `SUMI_FOCUS=1` | 集中モードで起動 |
| `SUMI_SEARCH=語` | 検索語を入れて起動 |
| `SUMI_BENCH_STARTUP=1` | 最初のフレームで終了（起動計測） |
| `SUMI_HOLD_MS=120000` | 指定 ms 後に終了 |

## Rust 版

同じ画面・同じ保存形式の比較用実装が `rust/` にある。

```bash
cd rust
cargo build --release --offline
SUMI_DATA_DIR=/tmp/sumi-shots ./target/release/sumi-rs
```
