# OSDey

**Single-Stick Text Input for VR**

*No keyboard. Just a stick.*

OSDeyは、片手のVRコントローラのスティックで文字を入力し、VRChatのChatboxに送るWindows用ツールです。モニターのOSDメニューを元にした入力方式で、かなと英字を上下左右で選びます。

**[Beta3のWindows x64セットアップをダウンロード](https://github.com/KAKURITU-P/OSDey/releases/download/V0.1.0-Beta3/OSDey-v0.1.0-Beta3-Setup-x64.exe)** · [プレリリースと変更点](https://github.com/KAKURITU-P/OSDey/releases/tag/V0.1.0-Beta3) · [詳しい使い方](docs/beta3.md)

## インストールと起動

1. Windows x64、.NET Framework 4.8、SteamVR、VRコントローラを用意します。Beta3のセットアップを開き、インストール先とショートカットを選びます。セットアップEXEは未署名です。
2. SteamVRを起動してから、ショートカットか `OSDey-Manager.exe` を開きます。利用する手を選び「待機を開始」を押します。
3. 指定したスティックの中央を長押しすると入力を開始します。最初は投稿オフの「練習」モードで操作を試せます。
4. VRChatへ送るにはVRChatでOSCを有効にし、OSDey管理画面の「VRChat に即時投稿」をオンにします。設定は切替時に保存され、次回も復元されます。選択項目の「送信」や「即送」でChatboxへ送出します。

Beta2またはBeta2.1から更新するときは、OSDeyを終了してセットアップで既存のインストール先を選びます。標準の場所にNode.js 24以上があれば再利用し、見つからない場合は同梱したNode.jsをOSDeyのフォルダーに配置します。Mozcのライブ変換はオフラインで動作します。

## スティックの操作

| 操作 | 動作 |
|---|---|
| 上 / 下 | 前後の項目へ移動。日本語・AlphabetのRootと文字一覧では、倒し続けると順送り |
| 右 | 選択、階層移動、文字確定 |
| 左 | 取消。Rootの先頭では末尾を1文字削除 |
| 中央を短押し | 日本語と英語を切り替え |
| 中央を短く2回押す | 定型文を開く |
| 中央を長押し | 入力開始 / 待機に戻る |

日本語は「あ行」から始まります。右、中央、右で「あ」。送信は日本語とAlphabetなら **↑ → →**、Morseなら **→ →**。方向操作の間に中央へ戻します。

管理画面からFull・Compact・Minimal・Hiddenを選べます。Fullは上下の項目と本文2行を表示します。オーバーレイはコントローラや視界に追従でき、ControllerとWristでは角度も調整できます。定型文と記号は、停止中に管理画面から追加・削除・並べ替えができます。

SteamVRの入力占有はバインディングや環境に依存します。機器別の確認事項は [SteamVRの実機手順](docs/steamvr.md) を参照してください。OSDeyが表示する送出結果はローカルのOSC送出を示します。

操作の練習や録画には、管理画面から開ける [Input Monitor](docs/input-monitor.md) を使えます。

## Mozcの入力例

VR内のFull表示で、次の文を片手のスティックで入力しました。手動の候補選択や変換確定をせず、Mozcのライブ変換で表示された文章です。

> なでしこという名前のプログラミング言語についてどう思う

## ソースからビルド

Windows x64でCMake 3.21以上、Ninja、C++17コンパイラ、.NET Framework 4.8を用意します。VR版の構成時に、OpenVRとMozcの固定バージョンを取得してSHA-256を照合します。

```powershell
cmake -S . -B build-vr -G Ninja -DCMAKE_BUILD_TYPE=Release -DOSDEY_VR=ON
cmake --build build-vr
ctest --test-dir build-vr --output-on-failure
.\build-vr\OSDey-Manager.exe
```

VRなしでツリーとOSCパケット生成を試す場合は、`OSDEY_VR` を外して `osdey.exe` をビルドします。セットアップ用のCMakeステージングとInno Setupの引数は [Windowsセットアップのビルド手順](docs/beta1.md#セットアップをビルドする) にあります。

## 開発・資料

開発の基準は `main` です。変更は作業ブランチで進め、GitHubのPRに差分・テスト結果・実機確認の範囲を記録します。配布版は統合済みコミットにタグを付けてビルドします。

- [操作ツリーと内部設計](docs/design.md)
- [SteamVR入力、占有とオーバーレイ](docs/steamvr.md)
- [かな漢字変換の調査とライセンス](docs/ime-research.md)
- [OSC検証とPhase 0の記録](docs/phase-0.md)

### 過去の版

| 系列 | 配布と資料 |
|---|---|
| Beta2.1 | [プレリリース](https://github.com/KAKURITU-P/OSDey/releases/tag/V0.1.0-Beta2.1) · [操作ガイド](docs/beta2.1.md) |
| Beta2 | [プレリリース](https://github.com/KAKURITU-P/OSDey/releases/tag/V0.1.0-Beta2) · [表示の変更](docs/beta2.md) |
| Beta1 | [プレリリース](https://github.com/KAKURITU-P/OSDey/releases/tag/V0.1.0-Beta1) · [セットアップと起動連動](docs/beta1.md) |
| Alpha1〜6 | [プレリリース](https://github.com/KAKURITU-P/OSDey/releases/tag/V0.1.0-Alpha1-6) · [各版の手順](docs/) |

OSDey本体は [MIT License](LICENSE) で公開しています。OpenVR、Mozc、Node.jsのライセンスは配布ファイルに同梱しています。
