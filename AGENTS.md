# TestTone — AGENTS

このリポジトリで作業する AI コーディングエージェント向けの要点サマリです。詳細は [CLAUDE.md](./CLAUDE.md) を参照してください。

## プロジェクト

- JUCE + WebView（Vite/React/MUI）のシンプルなテスト信号ジェネレータ
- ベースは ZeroComp（同シリーズ）の構成をそのまま継承（ビルド設定 / テーマ / ライブラリ）
- ユーザが触るのは Sine / Pink Noise トグル、Frequency、dBFS、On/Off の 4 つだけ

## ディレクトリ概観

- `plugin/src/` — JUCE プラグイン本体（C++）
  - `PluginProcessor.*`, `PluginEditor.*`, `ParameterIDs.h`
  - `dsp/ToneGenerator.*` — Sine（位相累積）+ Pink Noise（Voss-McCartney 7-stage）
  - `KeyEventForwarder.*` — WebView → DAW ホストのキーイベント転送
- `webui/src/` — Vite + React 19 + MUI v7 フロントエンド
  - `App.tsx` — Sine/Pink トグル + Frequency / dBFS スライダー + On/Off
  - `components/PresetSliderCombo.tsx` — 横スライダー + プリセット入りエディタブルコンボ（直接入力可）
  - `components/HorizontalParameter.tsx` / `ParameterFader.tsx` — 汎用フェーダー（現状 App.tsx からは未使用、再利用用に温存）
  - `components/LicenseDialog.tsx`, `components/GlobalDialog.tsx` — ダイアログ基盤
  - `hooks/useJuceParam.ts` — APVTS 購読の React フック（useSyncExternalStore ベース）

## 作業するうえでの原則

1. オーディオスレッド上では確保 / ロック / I/O を行わない
2. パラメータは APVTS に集約、UI との双方向同期は `WebSliderRelay` / `WebToggleButtonRelay` / `WebComboBoxRelay` + `Web*ParameterAttachment` で行う
3. TypeScript は `any` 禁止。購読系は `useSyncExternalStore`、`useEffect` は最小限
4. 新規 DSP クラスは `plugin/src/dsp/` に置き、`namespace tt::dsp` に統一、`CMakeLists.txt` の `target_sources` に登録
5. WebUI コンポーネントは疎結合・小さく

## ビルド

- Windows（本番配布）: `powershell -File build_windows.ps1 -Configuration Release` — WebUI ビルド → VST3 / CLAP / AAX / Standalone コンパイル → AAX 署名（`.env` に PACE 情報あれば）→ ZIP 梱包 → Inno Setup インストーラ生成
- Windows（開発）: `cmake -B build -G "Visual Studio 17 2022" -A x64 && cmake --build build --config Debug --target TestTone_VST3`
- macOS: `./build_macos.zsh`
- Linux（WSL2 Ubuntu 24.04 で動作確認）: `bash build_linux.sh` — VST3 / LV2 / CLAP / Standalone をビルドし `releases/<VERSION>/TestTone_<VERSION>_Linux_VST3_LV2_CLAP_Standalone.zip` を生成。LV2 は `if(UNIX AND NOT APPLE)` で Linux だけ有効化。CLAP は Windows / macOS / Linux のすべてでビルドする
- WebUI dev: `cd webui && npm install && npm run dev`
- 型チェックのみ: `cd webui && npx tsc --noEmit`

## テスト

- `tests/` のユニットテスト（Catch2）は、VST3 などの各形式をビルドする前に自動で走り、失敗するとビルドが止まる。コードもテストも変わっていなければ飛ばすので、普段の待ち時間は増えない
- テストだけ: `cmake --build build --config Debug --target TestTone-tests` → `ctest --test-dir build -C Debug --output-on-failure`
- `tests/support/` は 6 製品で同じ内容（どの製品でも成り立つべきこと: パラメータ、状態の保存、バス構成、ブロック長）。直すときは全製品に写す。製品ごとの違いは `tests/ProductConfig.h` に書く
- `tests/test_tone.cpp`（音量、周波数、ピンクノイズの傾き、ミュート）、`test_web_demo.cpp`
- パラメータの ID・範囲・既定値は `tests/parameters.txt` と照合する（変わると利用者のセッションが壊れる）。意図した変更なら、環境変数 `UPDATE_PARAMETER_SNAPSHOT=1` を付けてテストを 1 回実行し、差分をコミットする
- DSP を変えたら `wasm/src/` の Web デモ用の移植も同じに直す（テストが両者を比べる）
- 急いで繰り返すときは `-DTESTTONE_TEST_GATE=OFF`、GitHub に出られない環境では `-DTESTTONE_UNIT_TESTS=OFF`
- 実際の DAW での確認（画面、保存、キー入力など）は、リポジトリの親フォルダの `docs/daw-smoke-test/README.md` の手順で行う

## よく使う拡張ポイント

- 新規 APVTS パラメータ追加: `ParameterIDs.h` に ID 追加 → `createParameterLayout()` で登録 → `PluginEditor` に Web*Relay / Attachment 追加 → `.withOptionsFrom()` に追加 → WebUI 側 hook で購読
- 別の波形タイプを足す: `dsp/ToneGenerator.h` の `Type` enum を拡張し、`renderBlock` の分岐に追加
- 新規 DAW 互換対応: `KeyEventForwarder.cpp` の `resolveHostWindowForForwarding` / `handleDefaultPostMessage`

## AAX / PACE

- 認証情報・WrapGUID は **すべて `.env`** に書く（`PACE_USERNAME` / `PACE_PASSWORD` / `PACE_ORGANIZATION` / `PACE_KEYPASSWORD`）。ビルドスクリプトにハードコードしない
- `.env` は `.gitignore` 対象。新規プラグイン立ち上げ時は姉妹リポジトリ（ZeroComp 等）の `.env` をコピーして `PACE_ORGANIZATION` を当該プラグインの WrapGUID に差し替える
- **PFX は旧形式 (PBE-SHA1-3DES + SHA1 MAC) に変換しておく**。Win11 の `Export-PfxCertificate` は PBES2/AES-256 で書き出すが wraptool が読めず `Key file ... doesn't contain a valid signing certificate` で署名失敗する。OpenSSL (Git for Windows 同梱) で in-place 詰め直し: `pkcs12 -in <pfx> -nodes -passin pass:<pw> -out tmp.pem` → `pkcs12 -export -in tmp.pem -out <pfx> -passout pass:<pw> -keypbe PBE-SHA1-3DES -certpbe PBE-SHA1-3DES -macalg SHA1 -legacy`。詳細は `CLAUDE.md` 参照
