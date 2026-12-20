# かな漢字変換の技術調査

2026-12-20 ｜ Phase 0 ｜ Windows x64

**推奨は上流Mozcの変換器を使う小さな常駐子プロセスと、OSDey側のライブ変換制御の組み合わせ。** OSDeyが読みと選択状態を持ち、候補の生成だけを委任する。最初の評価では上流のOSS辞書を使い、外部辞書、Qtの設定画面、学習、AI補正を含めない。片側スティック占有の実機試験を優先する。今回の調査ではMozc系をビルド、導入、転載していない。

## 調査した版と比較方法

|対象|固定したコミット|確認箇所|
|---|---|---|
|[google/mozc](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/LICENSE)|`849994351a2f420191d147ae61ddd97b573c6c0b`|masterの変換・セッション・ビルド・辞書|
|[koyasi777/mozkey](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/LICENSE)|`86d203ca861904b2dc44710f9702136d48b8bc97`|mainの設定・セッション・Windows TSF・同梱物|
|[共通祖先のsession.cc](https://github.com/google/mozc/blob/be6dd36e2f38f849e26c3c9b35e67ca20525260f/src/session/session.cc)|`be6dd36e2f38f849e26c3c9b35e67ca20525260f`|GitHub compareで確認。両方の先端には別々の更新がある|
|[meltype/Meltype](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/LICENSE)|`36e45ed41f351ad5be0197f82760daca6e292ac0`|Windowsフロント、変換サービス、第三者通知|

Gitのファイル一覧に加えて共通祖先、[上流](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/session/session.cc)、[派生](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc)の実装を照合した。前二者のsession.ccには `LiveConversion` 名の処理がなく、派生では予約・再編集・表示・確定・補正がセッションに追加される。上流にも予測やリアルタイム変換用の選択肢があるので、名前の有無だけで上流の変換能力を判断しない。WindowsのAPIはMicrosoft Learnと[自作の照会コード](../src/ime.cpp)を参照した。

## 1. ライセンスと配布判断

OSDeyが独自に書くコードはMITを維持できる。下表は採用判断のための調査で、配布物全体をMITで再許諾できるという判断ではない。採用する実ファイルと生成データが決まった時点で再点検する。

|構成物|確認した条件と扱い|
|---|---|
|Mozc本体|[LICENSE](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/LICENSE)はBSD-3-Clause。ソースでは著作権、条件、免責を残す。バイナリでは同じ内容を同梱文書等に掲載し、無許可でGoogleや貢献者の推薦を示唆しない。各ファイルと[配布用クレジット](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/data/installer/credits_en.html#L65)の表記差も保存する。|
|Mozkey独自コードと改変|[READMEの明示条項](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/README.md#L1353-L1355)、[LICENSE](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/LICENSE)、[session.cc冒頭](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L1-L29)を照合。別記がない限りBSD-3-Clause。該当箇所を取り込むなら元の通知・条件・免責を維持し、例外と由来を個別照合する。今回は挙動のみを参考にする。|
|Mozc標準辞書|[dictionary_oss/README.txt](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/data/dictionary_oss/README.txt)に基づく混合データ。IPAdicはNAISTの著作権表記と後続条項、ICOT由来部分はNO WARRANTY等の規定を保持。沖縄辞書は原資料でPublic Domain扱い。Google日本語入力と語彙が異なる。辞書を一括してBSDと表示しない。|
|追加データ|[credits_en.html](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/data/installer/credits_en.html#L395-L730)に日本語用例辞書のBSD 2条項相当、TamachiのMIT、日本郵便データの権利不主張等。[MODULE.bazel](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/MODULE.bazel#L394-L420)で外部取得も確認。ビルド対象と生成データを照合し、収録分の原文を添付する。|
|Mozkeyのdaily辞書|[出典・条件](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/data/installer/DICTIONARY_NOTICES.md)、[固定入力一覧](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/tools/dictionary/locks/daily_sources.json)、[生成方針](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/data/dictionary_koyasi/README.md)。merge-ut生成物は混合。地名、SudachiDict（Apache-2.0とUniDic/NEologd等の追加表示）、人名（Apache-2.0）、独自文法データ等。日本語Wikipedia索引はコスト算出に使用。CC BY-SAの適用範囲・版、表示、改変物の扱いは再確認が必要。ニコニコ・pixiv交差辞書は生成コードのMITと原データの権利を分ける。生成物の全面再配布は保留。|
|C++と生成コード|上流[依存定義](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/MODULE.bazel#L34-L77)で[Abseil 20260107.1](https://github.com/abseil/abseil-cpp/blob/20260107.1/LICENSE)はApache-2.0、[Protobuf v37.0](https://github.com/protocolbuffers/protobuf/blob/v37.0/LICENSE)と[RE2](https://github.com/google/re2/blob/2025-11-05/LICENSE)はBSD 3条項系。Protobuf生成物は入力定義の権利とランタイムの条件の両方を見る。[Mozkey側](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/MODULE.bazel#L34-L46)のProtobuf指定は34.1。Windows Implementation Libraryは[MIT](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/data/installer/credits_en.html#L675)。テスト・ビルド専用依存とリンクされる実装を分け、解決後の版を採用する。|
|Qt・Windowsの配布物|[MozcのQt Base表記](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/data/installer/credits_en.html#L484)、[Mozkey通知](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/THIRD_PARTY_NOTICES.md#L16-L43)はLGPLv3。[Qtの要件](https://www.qt.io/development/download-open-source)を確認し、採用時は利用明示、LGPL/GPL本文、対応ソースの入手手段、差し替え・再リンクと必要な導入情報、改変デバッグの権利等を確保。静的リンクには特に注意。MSVCランタイムは[Microsoftの再配布条件](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files)を別途確認。|
|Mozkeyの任意AI補正|[Windows同梱物](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/win32/installer/zenz_runtime/licenses/THIRD_PARTY_NOTICES.md)は[Zenz v3.2 small GGUF Q5_K_M](https://huggingface.co/Miwa-Keita/zenz-v3.2-small-gguf/tree/c67e03e07d215c869f591b274c1631170d3e11fe)がApache-2.0、[llama.cpp/ggml](https://github.com/ggml-org/llama.cpp/blob/620d2225cc436ab0b001e3200e590e3b286ef9ab/LICENSE)がMIT。モデルとパッチ済み推論バイナリは別管理。ローカルCPU推論も実行ファイル、モデル、依存DLLの通知と資源を要する。標準構成から除外。|
|Meltype|[GPLv3本文](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/LICENSE)と[コードのSPDX](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/src/Meltype.Core/Ime/ImeProtocol.cs)はGPL-3.0-or-laterの適用を示す。[第三者通知](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/THIRD-PARTY-NOTICES.md)に改変Mozc、辞書、.NET、Protobuf、llama.cpp、Zenz、分野辞書のCC BY-SA等。MIT単独の本体にGPL部分を転記・リンクしない。独立利用でも通信の密結合や同梱の条件は別に確認する。|

**配布前の点検**　ターゲットごとに固定リビジョン・実際のリンク依存・生成辞書・モデル・DLLを列挙する。MITの著作権と許諾文、BSDの原文、[Apache-2.0 第4条](https://www.apache.org/licenses/LICENSE-2.0#redistribution)の本文・改変ファイルの明示・該当する通知やNOTICE、各辞書の表示と免責を配布物内に収録する。Mozkeyの対象辞書ならDICTIONARY_NOTICESとSudachiDictのLEGALも含める。URL一覧だけでは代替できない。コードとバイナリで条件を分け、対応ソース提供や再リンクの手順も実際に試す。今回の調査は最終バイナリの全推移依存監査を含まない。

## 2. WindowsとMeltype

- Microsoft IMEには[IFELanguage](https://learn.microsoft.com/en-us/windows/win32/api/msime/nn-msime-ifelanguage)があり、Open後の[GetConversion](https://learn.microsoft.com/en-us/windows/win32/api/msime/nf-msime-ifelanguage-getconversion)はひらがなから変換文字列を取得できる。単一の変換結果から対話的な全文節候補を得られるとは限らない。利用可能な実装・言語環境とGetJMorphResultの結果を別途評価する。
- [ImmGetConversionListW](https://learn.microsoft.com/en-us/windows/win32/api/imm/nf-imm-immgetconversionlistw)で固定読み「にほん」を自プロセスの新しいHIMCに照会したところ、必要バイト数は **0**。候補は取得できなかった。IMEの非対応、コンテキスト、設定等を切り分けていない。これだけでWindows全体の変換不可とは判断できない。
- 通常のIMEとして使う場合は自前の編集コンテキストで[ImmGetCandidateListW](https://learn.microsoft.com/en-us/windows/win32/api/imm/nf-imm-immgetcandidatelistw)や[ImmNotifyIME](https://learn.microsoft.com/en-us/windows/win32/api/imm/nf-imm-immnotifyime)の変換、選択、確定、取消を評価。TSF実装との互換性、フォーカス、対象IMEの差が課題。削除は読みを編集して再照会する。VRChatへのキー送出は使わない。
- Meltypeの[Windows版](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/docs/WINDOWS.md)にはIMEとキーボード方式がある。[ImeProtocol.cs](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/src/Meltype.Core/Ime/ImeProtocol.cs)と[pipe.rs](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/native/tip/impl/src/tip/pipe.rs)にはTSFとホスト間のJSON・名前付きパイプがある。[ConversionService.cs](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/src/Meltype.Core/Conversion/ConversionService.cs)では文節変換、入力中の非同期問い合わせ、MozcとZenzaiの使い分けを行う。[操作説明](https://github.com/meltype/Meltype/blob/36e45ed41f351ad5be0197f82760daca6e292ac0/docs/USAGE.md)には候補送り、文節選択、確定、読み編集がある。これらは内部通信と利用者向け操作であり、調査した版では外部から読みを入れ候補を受け取る安定した公開契約を確認できない。内部パイプの直接利用は見送る。

## 3. Mozcの組み込みと境界

|方式|実装と状態の持ち方|主な代償|
|---|---|---|
|A 直接リンク|C++からOssEngineFactory、ConverterInterface、Segmentsを利用。OSDeyが読み・選択を管理。|通信不要。Bazel依存、コンパイラやABI、障害の影響が本体に及ぶ。|
|B 専用の子プロセス|Aの処理を同梱する小さな常駐exeに閉じ、親子の標準入出力のパイプで要求番号、UTF-8の読み、文節範囲と候補を交換。|起動時間とプロセス分のメモリが必要。版を固定し、停止時も親に読みを残せる。公式の汎用変換コマンドを前提にしない。|
|C 既存client/session|Mozcクライアントから対応版serverへコマンドを送り、セッション単位で未確定文字、候補、履歴を管理。|機能を再利用できる。内部IPC、バージョン検査、既存プロファイル、キーマップと再起動処理に依存。|
|D Windows IME経由|インストールしたMozcを自前のTSF対応編集欄で使い、未確定・候補・確定通知を受ける。|別途IMEが必要。フォーカスと候補ウィンドウの制御が課題。Microsoft固有のIFELanguageをMozcでも使えると仮定しない。|

### A・Bでかなを直接渡す経路

1. [OssEngineFactory::Create](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/engine/oss_engine_factory.h#L41-L48)は[OssDataManager](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/data_manager/oss/oss_data_manager.cc)と生成済みmozc_data.incを使う。エンジンは使い回し、辞書と実装を同時更新する。OS側の辞書を無断で共有しない。
2. [ConversionRequestBuilder](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/request/conversion_request.h#L283-L313)でCONVERSIONを指定し、[SetKey](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/request/conversion_request.h#L432-L446)に非空のUTF-8かなを渡す。ローマ字化は不要。空キーはComposerから補完されるので空読みなら処理を取り消す。上流ではComposer指定が推奨されるため、文脈・表記候補の差を検証する。[サンプル](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/converter/converter_main.cc#L340-L353)のSetPreeditTextForTestOnlyを本番の契約にしない。
3. [StartConversion](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/converter/converter_interface.h#L49-L92)から[Segments](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/converter/segments.h)のconversion_segment(i)、candidates_size()、candidate(j)を読む。文節ごとの読み、候補値、選択番号を親にコピー。UTF-8のバイト位置をそのままUTF-16の添字に使わない。
4. [FocusSegmentValue、ResizeSegment、CommitSegmentValue](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/converter/converter_interface.h#L106-L161)の対象番号と履歴文節を区別する。候補移動は表示選択のみ。確定時に選択結果を保持してからFinishConversion。未確定取消はCancelConversion、履歴を含めた初期化はResetConversion。削除は読みを編集して再要求し、学習履歴の削除とは分ける。

### Cの候補経路

[ClientInterface](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/client/client_interface.h#L65-L100)のEnsureSession、SendKey、SendCommandを使用。[KeyEvent](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/protocol/commands.proto#L258-L282)のkey_stringとAS_ISにかなを入れる案、または[UPDATE_COMPOSITION](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/protocol/commands.proto#L444-L491)に読み全体を入れる案がある。後者は手書き向けで、[Session](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/session/session.cc#L542-L577)はPRECOMPOSITION/COMPOSITIONでのみ置換し、CONVERSION中は受け付けない。変換状態を解いてから再入力する。

内部の変換操作と[EngineConverter](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/engine/engine_converter_interface.h#L163-L234)の文節移動を区別する。Outputのpreedit、candidate_window、all_candidate_words、resultを読み、候補のフォーカス変更とSUBMITを分ける。[コマンド定義](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/protocol/commands.proto#L317-L385)と[ClientImpl](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/src/client/client_impl.cc#L369-L420)に従い再接続・版差を扱う。これはプロセス内のAPIまたはMozc独自IPCで、OSへの疑似打鍵を必要としない。既存サーバーの再起動やユーザー学習への干渉を避けたいのでBを優先する。

### ビルドと性能評価

[上流のWindows手順](https://github.com/google/mozc/blob/849994351a2f420191d147ae61ddd97b573c6c0b/docs/build_mozc_in_windows.md)は64ビットWindows 10以降、VS 2022のMSVC v143 x64/x86・ATL、Windows 11 SDK、Python 3.12以上、Bazelisk等を指定。x64のみならARM64部品は省略可能。上流のパッケージ手順はsrcで `python build_tools/update_deps.py`、Qtの条件確認後に `python build_tools/build_qt.py --release`、`bazelisk build package --config release_build --platforms=//:windows-x86_64`。NinjaとQt 6.9.1はパッケージ側の依存。Bでは専用のBazelターゲットを追加してGUI・インストーラーを外せるか依存グラフで検証する。**今回はいずれも未実行。**

- 配布量の参考値として固定版の[辞書原文10ファイル](https://github.com/google/mozc/tree/849994351a2f420191d147ae61ddd97b573c6c0b/src/data/dictionary_oss)はGitツリー上で計60,158,226 bytes。[Mozkey v1.4.0](https://github.com/koyasi777/mozkey/releases/tag/v1.4.0)のWindows x64 MSIは公開メタデータ上115,044,352 bytes。後者は別のリリースの製品全体。いずれもBの圧縮後容量や常駐量を表さない。
- サイズ、メモリ、変換時間、精度は比較実測なし。承認後に同じ辞書と固定読みで、配布zip・展開後の合計、初回起動と初回候補までの時間、親子合計のPrivate BytesとWorking Set、ウォーム時の中央値・95パーセンタイルを測る。入力待ち時間、IPC、変換、描画を分ける。短文、長文、固有名詞、連続削除で第一候補採用率と修正操作数も記録する。

## 4. Mozkeyのライブ変換を追う

|段階|派生版で確認した処理|
|---|---|
|製品設定|[config.proto](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/protocol/config.proto#L409-L431)のboolの既定はfalseだが、[ApplyMozkeyProductDefaults](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/config/config_handler.cc#L348-L366)は未指定時に有効化する。[句読点トリガー設定](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/config/config_handler.cc#L536-L543)が優先される場合は無効。[設定テスト](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/config/config_handler_test.cc#L122-L135)も参照。初期値228 ms、最小2文字。[実装上の範囲](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L261-L270)は遅延上限1000 ms、最小長1〜20文字。|
|受け付け|[MaybeScheduleLiveConversion](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L5559-L5610)と[開始判定](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L4756-L4793)は設定ON、COMPOSITION、パスワード以外、全角・半角ASCIIモード以外、末尾カーソルを確認。[読みの長さ・記号判定](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L387-L426)には装飾記号だけの入力等を除く処理がある。|
|デバウンス|0 msなら直ちに試す。待つ場合は世代番号と読みを保存し、[期限付きコールバック](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L5541-L5557)に[APPLY_LIVE_CONVERSION](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/protocol/commands.proto#L456-L522)を載せる。[遅延後の処理](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L5697-L5745)で待機状態・世代・キー・現在の読みやモードを再照合する。|
|Windows依存|[tip_edit_session.cc](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/win32/tip/tip_edit_session.cc#L315-L337)が遅延コマンドを渡し、[tip_text_service.cc](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/win32/tip/tip_text_service.cc#L1144-L1190)のSetTimerと[タイマー受信](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/win32/tip/tip_text_service.cc#L1832-L1869)がTSFの編集に戻す。変換判断は共有session側、タイマー・描画・フォーカスはフロント側にまたがる。|
|読みと継続|[表示前の読みを保存](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L4778-L4803)し、[Composerを維持したCONVERSION](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L4897-L4912)として扱う。追加文字では[編集用の解除](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L4620-L4641)と[再予約](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L9563-L9579)が働く。表示した漢字を次の生の読みにはしない。|
|手動候補|[Space等で通常変換へ移行](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L3670-L3699)し、候補リストを有効にしてキーマップを処理。Zenz表示を先に外す分岐や[予測への移行](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L11405-L11442)がある。|
|明示確定と例外|[Commit](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L9855-L9877)は保留中の表示、Zenz、通常確定などを区別する。[Enter待ち中のテスト](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session_test.cc#L11712-L11761)を参照。Shift英字移行時に表示中の結果を確定する[テスト](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session_test.cc#L13275-L13311)もある。OSDeyの言語切替ではこの自動確定を採用しない。|
|削除|[Delete/Backspace](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L11241-L11284)でライブ表示を取り消し、Composerの読みを編集。空なら取消、残れば[編集後の即時再評価](https://github.com/koyasi777/mozkey/blob/86d203ca861904b2dc44710f9702136d48b8bc97/src/session/session.cc#L4745-L4754)を試す。通常の追加入力と待ち方が違う。|

**選択肢の比較**　Mozkey全体なら既存の候補制御を活かせるが、IME導入、キー操作、設定、辞書・補正機能まで検証範囲が広がる。ライブ部分だけの移植にもSession、Composer、Config、protobuf、コールバック、学習や表示の状態が絡む。OSDeyの用途では上流の候補生成を使い、待ち時間、世代、手動選択だけを独自の小さな制御処理で扱う方が、操作仕様を保ちやすい。変換アルゴリズム、語彙、評価関数は開発しない。

## 5. OSDeyのライブ変換案（未実装）

`確定済み本文` と `未確定の読み`、`世代番号`、`候補と対象文節` を分ける。表示は本文とプレビューの合成。変換中も入力スレッドで待たない。

1. かな確定のたびに読みに追加して世代を進める。短い間は読みをそのまま表示。初回実験値は3文字・250 msとし、2文字・待ち0〜300 msも試す。かな入力間隔と表示の揺れを実測して決める。
2. 最後の変更から待ち時間を経て全文の読みをBに渡す。処理中は最新要求だけを待たせる。返信時に世代・読み・モードが一致し、手動選択中でないときだけ仮表示。タイムアウト、停止、候補なしでは読みを維持する。
3. 「変換候補変更」で現在文節の候補選択に入り、上下循環、右で選択・次文節、左で未確定操作を取り消しRootへ戻る。読みへ戻したら次の編集まで自動再変換を休止。「変換確定」のみがプレビューまたは読みを本文に移す。
4. 「削除」は選択を解除して読み末尾を1文字削り、再評価する。読みが空のときだけ確定済み本文を1書記素削除する。言語切替時は世代を進めて返信を無効化し、読みを挿入位置付きで保留。英字追加後に戻っても元の位置で再開できるようにする。保留位置をまたぐ削除は読みを解決するまで止める。
5. 保留中の読みがあれば「送信」を止め、明示確定か取消を求める。空・上限超過も送らない。期限到来、候補閲覧、言語切替、確定、再接続のいずれでもOSCを送出しない。

期待する表示例は「きょ → きょ」「きょう → 今日」「きょうは → 今日は」「きょうはさむい → 今日は寒い」。候補は辞書、文脈、設定に依存する。検証では表示の一致に加え、遅い旧返信の破棄、削除後の読み、未確定中のOSCゼロ件、明示送信1回につき最大1件を確認する。

## 6. 比較表

難易度はOSDeyへの導入を想定した相対評価。品質と速度の欄は予想要因で、ベンチマーク結果ではない。

|方式|ライセンス適合性|本体MIT|実装難度|配布難度|保守性|品質を左右する要因|応答の要因|オフライン|外部依存|親和性|
|---|---|---|---|---|---|---|---|---|---|---|
|Windows標準IME|OSの公開APIを利用|可|中〜高|低|環境差あり|IME版・設定|コンテキストと候補取得|ローカル機能なら可|言語機能・IME|中。照会は未成功|
|Meltype外部連携|GPLと通信境界を要確認|独立利用なら検討可|高|同梱時高|内部通信の変更に弱い|辞書・Zenzai|IPC・任意推論|ローカル変換可|Meltype|低。公開契約未確認|
|Mozc直接 A|BSD＋各依存の通知|可、別条件維持|高|中〜高|ABIと依存更新が直結|OSS辞書・文脈|IPCなし、初期化あり|可|組み込みライブラリ|中〜高|
|Mozc独立 B|同梱分の通知が必要|可、別条件維持|中〜高|中|内部APIを子に限定|Aと同じ辞書なら同条件|常駐後もIPCあり|可|専用exe|高|
|Mozc＋OSDey制御 B併用|Bと同じ、制御は自作|可|中〜高|中|タイマーと選択を単体試験可|候補自体はBと同じ|待ち時間＋B。旧返信破棄|可|専用exe|最優先|
|Mozkeyのライブ実装活用|BSD例外・辞書・Qt・AI要点検|対象限定で可|高|高|派生と上流の両方を追う|追加辞書・任意補正|初期228 ms＋変換、補正は別|ローカル構成可|派生IMEまたは改変群|挙動は参考、移植は低|
