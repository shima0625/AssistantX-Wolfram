# 出典とライセンスの適用範囲 / Third-party notices

このリポジトリのコードと文書には[MIT License](LICENSE)を適用します。次のものは対象外です。

The MIT License covers the code and documents in this repository. It does not cover the following.

## AssistantX plugin SDK

- 作者 / Author: Requis (ObscureMosquito)
- ソース / Source: [ObscureMosquito/AssistantX](https://github.com/ObscureMosquito/AssistantX), commit `5a60867f7c04f33393c41ecf836e2ce8e3e00b70`

AssistantXの公式の[プラグイン開発手順](https://github.com/ObscureMosquito/AssistantX/blob/5a60867f7c04f33393c41ecf836e2ce8e3e00b70/Plugins/README.md)に従い、SDKの`AssistantXPluginSDK.m`をプラグインに組み込んでいます。SDKのソースはこのリポジトリに収録せず、ビルド時に元のリポジトリから取得します。権利は作者に帰属します。

The plugin is compiled with `AssistantXPluginSDK.m`, as the official AssistantX plugin documentation describes. The SDK source is not included here; the build downloads it from the original repository. All rights remain with its author.

## Mbed TLS

[Mbed TLS](https://github.com/Mbed-TLS/mbedtls) 3.6.8をプラグインに組み込んでいます。Apache License 2.0またはGPL 2.0以降で提供されており、ここではApache License 2.0に従います。本文は`LICENSE.mbedtls`としてDEBに同梱します。

The plugin contains Mbed TLS 3.6.8, used under the Apache License 2.0. Its text is included in the DEB as `LICENSE.mbedtls`.

## Root certificates

DEBの`cacert.pem`は、curlプロジェクトがMozillaの証明書一覧から作成した[2026-12-03版](https://curl.se/docs/caextract.html)を変更せずに収録したものです。[Mozilla Public License 2.0](https://www.mozilla.org/MPL/2.0/)が適用されます。

`cacert.pem` in the DEB is the unmodified 2026-12-03 edition of Mozilla's certificate list as converted by the curl project, under the Mozilla Public License 2.0.

## WolframAlpha, Wikipedia, Siri

回答と画像は[WolframAlpha](https://www.wolframalpha.com/)が提供し、利用者自身のAppIDで取得します。日本語の名前の対応は[Wikipedia](https://www.wikipedia.org/)から取得します。Siriのカードは、端末にあるものを実行時に使います。いずれもこのリポジトリとDEBには収録していません。

Answers and pictures come from WolframAlpha through the user's own AppID, and Japanese names from Wikipedia. Siri's card is part of iOS and used at run time. None of them is included in this repository or the DEB.

WolframAlphaはWolfram、SiriはAppleの商標です。/ WolframAlpha is a trademark of Wolfram; Siri is a trademark of Apple.
