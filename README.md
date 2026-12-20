# OSDey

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
"RRDRURRCRRURURQ" | .\build-core\osdey.exe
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

**OSCを有効にする場合**　VRChatでOSCを有効にし、実行時に `--osc` を追加します。両方の実行ファイルで「操作 → 送信」を選んだ時だけ本文を `127.0.0.1:9000` に送ります。Chatboxに即時投稿され得ます。送出後も本文を残すため、繰り返し選択すると再送します。UDPの到達確認はありません。

## 資料

- [操作ツリーと内部設計](docs/design.md)
- [SteamVRの取得と占有、Overlay、実機試験](docs/steamvr.md)
- [かな漢字変換の調査とライセンス比較](docs/ime-research.md)
- [OSC仕様、検証記録、Phase 1の判断基準](docs/phase-0.md)

変換確定、候補変更、定型文はメニュー上のみです。PC管理画面、製品用の入力開始・終了操作は未実装です。

OSDeyのコードは[MIT License](LICENSE)で公開します。外部依存には各提供元の条件が適用されます。
