# OSDey v0.1.0-Beta1

Windows x64のSteamVR用文字入力ツールです。基本操作は [Alpha6の操作ガイド](https://github.com/KAKURITU-P/OSDey/blob/V0.1.0-Alpha1-6/docs/alpha6.md) を参照してください。

## インストール

セットアップの初期インストール先は `%LOCALAPPDATA%\Programs\OSDey` です。好きなフォルダーへ変更し、スタートメニューやデスクトップへのショートカット作成を選べます。ショートカットの起動先は OSDey-Manager.exe です。

セットアップは `%ProgramFiles%\nodejs\node.exe` にあるNode.js 24以上を再利用します。適合する版が見つからない場合は、公式Node.js 24.24.0 x64とライセンスをOSDeyのmozcフォルダーに配置します。システムのNode.jsやPATHは変更しません。セットアップはオフラインで実行できます。

## VRChat連動

管理画面の「VRChatのPCVR起動時にOSDeyを待機させる」は初期値オフです。オンにすると、Windowsログイン後にこのユーザーのセッションでVRChatとSteamVRを検出し、管理画面を開いて待機を開始します。すでに開いている管理画面の設定を自動で変更することはありません。SteamVRは先に起動しておいてください。VRChatを一度閉じて再起動するまで、同じ起動に対して繰り返し管理画面を開くことはありません。

設定をオフにすると検出が終了します。VRChatの終了時にOSDeyを自動で終了する機能はありません。連動起動時も投稿はオフです。

## セットアップをビルドする

Windows x64で `cmake -S . -B build-beta1 -G Ninja -DOSDEY_VR=ON -DCMAKE_BUILD_TYPE=Release` を実行します。ビルドとCTestの後、`cmake --install build-beta1 --prefix build-beta1/payload` で配布用ファイルをまとめます。

公式Node.jsの `node-v24.24.0-win-x64.zip` をSHA-256で照合し、展開します。

```text
97cde0e6f2bfc44422cdb37ea507ca06f257b8bd70852ee532d44684e46561fc
```

Inno Setup 6.7.4のISCCで `installer/osdey.iss` をコンパイルします。`/DPayload=<CMake install先の絶対パス>` と `/DNodeRoot=<Node.jsの展開先の絶対パス>` を指定します。
