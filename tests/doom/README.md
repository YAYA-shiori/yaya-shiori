# ssp_doom の計算（YAYA のインタプリタ）の計測と、結果の突き合わせ

ssp_doom（`D:\ssp_src_set\ssp\ghost\ssp_doom`）は、ワーカースレッドで DOOM 本体を YAYA の辞書として走らせ、毎フレーム画面（`DB` 配列）から SSP へ送る文字列を作る。2026-12-06 に SSP 上の計測で「YAYA の演算エンジン律速」になったので、`yaya.exe` 単体で同じ計算を回して測る台を作った（`run_doom_bench.ps1`）。

- ゴースト本体は持ち込まない。実行のたびに `-Master`（既定は上のゴーストの `ghost\master`）から `*.dic` と `maps\E1M1.txt` を `%TEMP%\yaya_doom_bench` に写す
- `yaya_base`（SHIORI/3.0 の枠組み）は外し、`bench_doom.dic` の `request`（`?? 式` を EVAL）で駆動する。`DlInit()` が `DoomInit`（データの読み込みとマップの準備）を行う
- 辞書の load は 2〜16 秒（PC のウイルス対策の状態で変わる）、`DlInit()` は 3〜4 秒

## 使い方

```powershell
pwsh -NoProfile -File tests/doom/run_doom_bench.ps1 -Exe Release_EXE\yaya.exe -Set bench    # 1 フレームの ms
pwsh -NoProfile -File tests/doom/run_doom_bench.ps1 -Exe Release_EXE\yaya.exe -Set play     # 結果の digest（基準版と比べる）
pwsh -NoProfile -File tests/doom/run_doom_bench.ps1 -Exe Release_EXE\yaya.exe -Set phases   # 各段の ms
```

- **突き合わせ（`-Set play`）**: キー入力（前進・旋回・撃つ・使う・横移動）を与えながら 300 フレームずつ 2 回。各 20 フレームごとに、画面配列のハッシュと、タイル版・バルーン版のフレーム文字列の MD5 を畳んだ digest を返す。ゲームは決定的なので、基準版の `yaya.exe` と digest が一致すれば、敵・スプライト・特殊効果を含めて結果が変わっていない。2026-12-07 の最適化では、Win32 VC6 / x64 / MinGW の基準版と新版が一致した（`AEF40053AC990EA6B637F8309AD28C5F lt=600`、`354EA4707CFFAC5F1B84BB588077065F lt=1200`）
- **速度（`-Set bench`）**: 結果の `best_block_per_frame` は 20 フレームごとのブロックの最小。時計が約 15.6ms 刻みで PC のノイズも大きいので、変更の前後を交互に何度か流して最小で比べる。`chk` は最初の 20 フレームが `51FE53D5EC0F14CDABA338F0DE05D0EE`
- 結果（2026-12-07、VC6 Release EXE、1 フレームあたり）: 基準 約 98ms → 約 25ms（render 75→21、build 21→6）

## 2026-12-07 の最適化の要点

[CLAUDE.md の「演算エンジンの高速経路」](../../CLAUDE.md) を見ること。最大だったのは、配列要素 1 回の読み書きごとに `[序数, デリミタ]` の配列を作っていたこと（98→46ms）。残りは `{}` に入るたびの確保（VC6 の空の `std::vector` のコピー）、グローバル変数表、小さなアクセサの展開、整数演算・文字列連結・単純な代入の直接処理。

## SSP 上での確認（ssp_doom 側の計測台 `tools/sampling_profiler`）

`run_doom.ps1 -YayaDll <map 付きの yaya.dll>` で、ゴーストの `yaya.dll` を差し替えて測る。ワーカーの実フレームレートは、ゴーストに `OnDlProbe`（`DL_SEQ` と `GETTICKCOUNT()` をファイルへ書く）を一時的に足し、SSTP の `NOTIFY` で 2 回読むと出せる（2026-12-07 は tiles 9.3→32.9fps、balloon 8.4→31.3fps）。

## 未実施の確認（2026-12-07 に PC を止めるため中断。最終版の作業ツリーで続きをやる）

最終版（演算エンジンの最適化一式）で済んでいるもの: Win32 Release EXE / Debug EXE の `run_edge`・`run_reg`・play の突き合わせ・`run_thread`（すべて基準版と一致 / ALL OK）、x64 Release の `run_edge`・`run_reg`（差分 0）、MinGW のビルド。それ以前の版（`SubstSimple` の複合代入より前）で通ったもの: 乱数の経路（種 1,2,3,12345）、`stack_guard`、DLL 側の試験（`dll_host` 4 モード、`run_multi_parse`）、x64 / MinGW の play の突き合わせ、SSP 上の計測。

残り:

1. **x64 Release / x64 Debug / MinGW の最終版で**: play の突き合わせ（上の digest と一致）と `run_thread.ps1`。x64 Release は `run_edge`・`run_reg` まで通っている。x64 Debug は遅い（play 600 フレームで数分）
2. **最終版で再実行**（最終版の DLL = `Release\yaya.dll` を使う）: `tests/thread/dll_host.c` の 4 モード、`run_multi_parse.ps1 -Dll Release\yaya.dll`、`tests/call/stack_guard.ps1`
3. **乱数の経路を最終版で**: `ayavm.cpp` の `CAyaVM::load` に `getenv("YAYA_TEST_SEED")` の一時パッチを入れて基準版（HEAD に同じパッチ）と `run_reg.ps1 -Out` の出力を種 1,2,3,12345 で比べる（`tests/call/README.md` の「乱数の経路」）。**検証後にパッチを必ず外す**
4. **SSP 上**: 最終版の `yaya.dll` で `run_doom.ps1`（tiles / balloon）を取り直す
5. **POSIX（Linux / macOS の CI）**: 未確認。コミットを push したあと `gh workflow run posix-build.yml --ref 600`。clang で `std::swap`・`__attribute__((always_inline))`・`CVarTable` のビルドを確かめる
6. リリースする場合は、版数を上げる（`manifest.cpp` の `aya_version`、`aya5.rc`）。今回のコミットでは上げていない

基準版の `yaya.exe` が要るときは、HEAD の1つ前（`f62887b`）を `git stash` か `git worktree` でビルドする。
