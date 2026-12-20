# SteamVRの入力取得、占有とOSD

## 最初に判定すること

**片側スティックだけを実行中に切り離せるかは未確定。** OpenVRにはシーンアプリと重なる入力元を抑制する実験機能がある。VRChatのSteamVR経路で、実際のバインディングとコントローラを使って検証するまで「占有可能」と判定しない。通常の読み取りには遮断効果を期待しない。

|方式|できること|制約・判断|
|---|---|---|
|OpenVR / SteamVR Input|アクションとデバイスを指定し、位置と押し込みを読む|読み取り成功は他アプリへの配信停止を意味しない|
|Overlayのグローバル優先度|設定が有効なとき、競合する入力元をシーン側で抑制することを要求|公式SDK内の実験機能。実効範囲、他のOverlayとの競合、解除は要実測|
|ユーザーのSteamVR Bindings|VRChat側の移動・旋回・クリック等を手動で割り当て直す|ゲームごとの静的な代替。自動復帰を保証できず、ユーザー設定は書き換えない|
|ドライバ・仮想デバイス|独自デバイスの軸・ボタン・姿勢をSteamVRへ提供できる|追加インストールが必要。新設しただけでは元デバイスの入力を止められない。二重入力、トラッキング、役割競合、クラッシュ時の復帰が課題。Phase 0では不採用|

### 取得経路

[VRChat SteamVR Input 2.0](https://docs.vrchat.com/docs/steamvr-input-20)は操作の文脈ごとにアクションセットを使う。対象はSteamVR経由のPCVRのみ。別ランタイムの経路へ同じ抑制が及ぶとは仮定しない。

1. [vr.cpp](../src/vr.cpp)は `VRApplication_Overlay` で初期化。最初のPollNextEventやUpdateActionStateより前に[マニフェスト](../actions/actions.json)の絶対パスを設定する。[IVRInputの宣言](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/headers/openvr.h#L5349-L5380)と[マニフェスト仕様](https://github.com/ValveSoftware/openvr/wiki/Action-manifest)を参照。
2. `/actions/left` または `/actions/right` だけを有効化し、`ulRestrictedToDevice` と各読み取りに同じ `/user/hand/left` または `/user/hand/right` を指定する。既定は[Touch](../actions/oculus_touch.json)と[Index](../actions/knuckles.json)のjoystick position（vector2）とclick（boolean）のみ。トリガー、グリップ、姿勢、骨格には割り当てない。
3. UpdateActionStateの後、GetAnalogActionDataとGetDigitalActionDataの成否と両方のbActiveを確認。いずれか無効、またはDashboard表示中は入力を止め、操作途中の選択を解除する。[SteamVR Input](https://github.com/ValveSoftware/openvr/wiki/SteamVR-Input)のactiveOriginやバインディング画面は実機で物理入力元を確かめる手掛かりになる。

### 遮断の候補と復帰

- [OpenVR 2.15.6の優先度定義](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/headers/openvr.h#L5283-L5328)と[2.18.4のヘッダー](https://github.com/ValveSoftware/openvr/blob/89a78f2224fae83a99334ee87609be92daed17f1/headers/openvr.h)にOverlay用の `0x01000000〜0x01FFFFFF` がある。設定キーは[globalActionSetPriority](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/headers/openvr.h#L3087)。[Valve開発者の説明](https://github.com/ValveSoftware/openvr/issues/1236)は導入時の経緯。現在の粒度を保証する資料としては使わない。
- 優先度は競合する**入力元**を基準に働く。押し込みやtouchの扱い、複合割当、別名のデバイス入力、左右の境界は未確認。設定画面が存在しない、設定を読めない、競合が想定外なら試験を中止する。OSDeyはSteamVR設定を一切変更しない。
- 起動時の優先度は0。`--allow-test` とコンソールのBで、入力が有効かつ実験設定が読める場合に最小のグローバル優先度を要求する。[タイマー](../src/override.hpp)で10秒に制限。B再押下、設定無効、Dashboard表示、入力無効で要求を取り下げる。入力無効の検知は更新後のため、次回更新で優先度が0になる。READ時も本文の編集は続く。優先度変更時は再度中央に戻す必要がある。
- 正常終了と例外時は優先度0の更新を試み、Overlayを破棄してVR_Shutdownする。QとCtrl+Cに対応。強制終了ではこの後処理を実行できない。タイマーはアプリが動いている場合にのみ有効。ハング、強制終了、SteamVR側の解放待ちに対する保証はない。
- [Valve Driver API](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/docs/Driver_API_Documentation.md)のIVRDriverInputは自デバイス用のCreate/Update系。第三者コントローラを選択的に消費する汎用フィルターとしては扱えない。VRChatへの注入、メモリ変更、アンチチート回避は行わない。

## HMD内のOSD

[IVROverlay](https://github.com/ValveSoftware/openvr/blob/0924064316de3effbcd1acf1e309182a2deb1c05/headers/openvr.h#L4180-L4513)のCreateOverlayと[SetOverlayTransformTrackedDeviceRelative](https://github.com/ValveSoftware/openvr/wiki/IVROverlay%3A%3ASetOverlayTransformTrackedDeviceRelative)を使い、HMDから前方0.9 m、下0.20 m、幅0.54 m、透明度設定のalpha 0.90とする。値は調整前。位置追従の不快感、遮蔽、文字サイズを測定する。

[描画処理](../src/osd.cpp)は768×180のGDI画像を作り、表示内容が変わったときだけSetOverlayRawで更新。現状はCompact相当の状態・現在項目・本文末尾18文字とHidden。Fullでは周辺候補、Minimalではモードと文章だけを表示する計画。表示状態を切り替えても入力ツリーは共通。高頻度更新が重ければ計測後にD3Dテクスチャを検討する。

## 実機試験票（未実施）

安全に操作できる非公開のテスト環境で、OSCは無効のまま行う。機種、SteamVRとVRChatの版、左右、使用バインディング、実験設定、操作文脈を記録する。識別番号や入力本文は記録しない。各行を左右入れ替えて行う。

1. OSDey停止時に対象の軸・クリックがVRChatにどう効くかを確認する。割り当てが元々ない操作は遮断成功に数えない。対照操作として反対側の軸、Use、Grab、手の位置・姿勢と指の動作を確認。必要なら[Udon Input Events](https://creators.vrchat.com/worlds/udon/input-events/)を観測できるテストワールドを使う。
2. `osdey-vr.exe left --allow-test` を起動。実効割当が左スティックだけか確認し、READ時にOSD選択とVRChatの元の動作の両方を確認。設定OFF時はBでOVERRIDE REQUESTにならないことを確認する。
3. 試験者が元の設定を控え、SteamVR開発者設定の「Experimental overlay input overrides」相当を有効にできる場合のみ、中央でBを押す。`OVERRIDE REQUEST` は要求中の表示。対象の軸・クリックがOSDeyに届き、同時にVRChatの対象動作だけが止まることを観察する。
4. 反対側スティック、両手のトリガー・グリップ、頭・手・指の追従を同時に試す。通常移動、旋回、メニュー、複合割当で試し、他の機能が止まる、入力が漏れる、姿勢が飛ぶ場合は不合格。
5. B解除、10秒経過、Q、Ctrl+C、Dashboard、接続断と再接続、試験プロセスのみの強制終了を別々に試す。軸を倒したままの解除も含め、元の動作への復帰時間、押しっぱなし、二重入力を記録。戻らない場合は入力試験を止め、元の設定へ戻し、必要に応じSteamVRを再起動する。
6. 最後に元の設定へ戻す。対象のみの遮断・対照操作の維持・復帰の全てが再現した環境に限り、サポート対象候補とする。失敗時は共有入力の制約を表示し、製品用の自動占有を有効にしない。
