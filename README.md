# OSDey

## Betaの開発

Alphaの最終スナップショットは [V0.1.0-Alpha1-6](https://github.com/KAKURITU-P/OSDey/releases/tag/V0.1.0-Alpha1-6) です。Betaの変更は main から作業ブランチを切り、GitHubのPRで差分、テスト結果、実機確認の有無を記録します。統合したコミットを基準に配布ビルドとタグを作ります。

## v0.1.0-Beta2.1

[Beta2.1の変更と設定](docs/beta2.1.md) ｜ OSC送信モードの保存、Full表示の統一、スティック順送りと回転設定、記号の管理、管理画面の整理。

## v0.1.0-Beta2

[VR内の表示](docs/beta2.md) ｜ Compactの文字を大きくし、上段に言語と投稿状態を表示します。

## v0.1.0-Beta1

[WindowsセットアップとVRChat連動](docs/beta1.md) ｜ インストール先、ショートカット、Node.jsの同梱と管理画面の起動設定。

## v0.1.0-Alpha6

[表示の更新](docs/alpha6.md) ｜ Fullの本文を2行にし、候補選択中は現在の候補を大きく表示します。定型文には右で行う動作を表示します。

## v0.1.0-Alpha5

[定型文のショートカット・設定保存・入力中表示](docs/alpha5.md) ｜ 中央を短く2回押すと定型文を開きます。管理画面を閉じると設定を保存します。投稿は毎回オフで起動します。

## v0.1.0-Alpha4

[定型文の管理と描画更新](docs/alpha4.md) ｜ 管理画面の停止中に「定型文を管理」から設定。日本語・Alphabetでは ↑ → ↑ ↑ → で定型文を開きます。「即送」は投稿オンのとき、選択した文だけを右で投稿します。D3D11の実機でのちらつき改善は未確認です。

## v0.1.0-Alpha3

[削除・ライブ変換・送信の使い方](docs/alpha3.md) ｜ Root初期位置で左に倒すごとに1文字削除。日本語・Alphabetの送信は ↑ → →。VR版の変換はローカルのMozc WASMとNode.jsを使用。管理画面は既定で投稿オフ。

## v0.1.0-Alpha2

[手元追従と管理画面の使い方](docs/alpha2.md) ｜ 既定のBillboardは入力側の手を追い、表示面が顔を向く。Controller、Wrist、Headも管理画面で切替可能。CLIでは `osdey-vr.exe right --anchor billboard`。Alpha1と同じ視界固定は `--anchor head`。

## v0.1.0-Alpha1

[管理画面と長押し操作の使い方](docs/alpha1.md) ｜ Windows x64、.NET Framework 4.8、SteamVR。下記のVRビルドで OSDey-Manager.exe も生成する。通常起動は待機状態。指定側を中央で1秒押すと入力開始、再度長押しで待機に戻る。--allow-test は従来の10秒試験専用。管理画面から投稿するときは「VRChat に即時投稿」を明示的に選ぶ。

## Phase 0 の概要と検証手順

**Single-Stick Text Input for VR**

*No keyboard. Just a stick.*

有限Tok［浪漫きこう］のPCVR向け文字入力プロジェクトです。モニターのOSDメニューのように、片手のスティックを上下左右に倒して文字を組み立てます。主な用途はVRChatのChatbox。名前は「OSD Keyboard」から、物理キーボードを象徴するKを外したものです。

> **Phase 0 / 技術検証版**　片側スティックの遮断は実機未検証です。通常起動ではVRChatにも移動・旋回などの入力が届き得ます。OSCは既定で無送信です。正式Releaseはありません。

## 最初の一文字

日本語は「あ行」から始まります。**右 → 右** で「あ」、**下 → 右 → 上 → 右 → 右** で「が」。倒すたびに中央へ戻します。文字が決まるたびに先頭へ戻るので、直前の文字にかかわらず同じ経路を使えます。

|操作|日本語・Alphabet|Morseの符号入力中|
|---|---|---|
|上 / 下|前 / 次へ循環|短点 / 長点|
|右|選択・階層移動・文字確定|文字確定。Rootでは操作メニュー|
|左|未確定操作を取り消しRootへ|同左|
|押し込み|日本語と英語を切替|同左|

「操作」内の言語切替でも切り替えられます。長押し、斜め入力、トリガー、グリップは不要です。

## HMDなしで試す

Windows x64、CMake 3.21以上、Ninja、C++17コンパイラを用意し、PowerShellでプロジェクト直下から実行します。動作確認はMinGW-w64 GCC 15.2で行いました。

```powershell
cmake -S . -B build-core -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-core
ctest --test-dir build-core --output-on-failure
"RRDRURRCRRURRQ" | .\build-core\osdey.exe
```

`U D R L C` は上、下、右、左、押し込み、`Q` は終了です。大文字を1行ずつ、またはまとめて入力できます。上の例は「あがA」を作り「操作 → 送信」まで進みます。末尾の `DRY RUN  32 bytes` はパケット作成のみを示します。英語の方式は既定がAlphabet、`--morse` で国際モールスです。どちらも日本語から開始します。

## SteamVRの試験

```powershell
cmake -S . -B build-vr -G Ninja -DCMAKE_BUILD_TYPE=Release -DOSDEY_VR=ON
cmake --build build-vr
ctest --test-dir build-vr --output-on-failure
.\build-vr\osdey-vr.exe --probe
```

VR版の構成時に[Valve OpenVR SDK 2.15.6](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/LICENSE)から固定した4ファイルを取得し、SHA-256を照合します。DLLとライセンスはビルド先にだけ置きます。`--probe` は描画バッファとランタイムを調べます。SteamVRを起動する操作は行いません。

SteamVRを起動して接続を確認したら `.\build-vr\osdey-vr.exe left` または `right` を実行します。TouchとIndex向けの暫定バインディングを含みます。`--hidden` でOSDなし、`--morse` も併用できます。試験用コンソールで `Q` を押すと終了します。優先度試験の前に[実機手順](docs/steamvr.md)を読んでください。

**OSCを有効にする場合**　VRChatでOSCを有効にし、実行時に `--osc` を追加します。両方の実行ファイルで「操作 → 送信」を選んだ時だけ本文を `127.0.0.1:9000` に送ります。Chatboxに即時投稿され得ます。通常のVR入力では投稿送出後に本文を消去して待機に戻ります。コンソールや診断用の --allow-test では本文が残ります。UDPの到達確認はありません。

## 資料

- [操作ツリーと内部設計](docs/design.md)
- [SteamVRの取得と占有、Overlay、実機試験](docs/steamvr.md)
- [かな漢字変換の調査とライセンス比較](docs/ime-research.md)
- [OSC仕様、検証記録、Phase 1の判断基準](docs/phase-0.md)

Alpha3のVR版は変換確定と候補変更に対応。コンソール版はかな入力のみ。定型文はAlpha4のVR版で利用できます。

OSDeyのコードは[MIT License](LICENSE)で公開します。外部依存には各提供元の条件が適用されます。
