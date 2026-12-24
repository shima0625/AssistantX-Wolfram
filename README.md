# AssistantX Wolfram

[English](README.en.md)

> [!CAUTION]
> **このTweakは、生成AIとの対話によるバイブコーディングで開発しています。コードと文書にAI生成部分があります。**

iOS 6のSiriに、WolframAlphaの回答を戻すTweakです。iOSに残っているWolframAlpha専用のカードに、今のWolframAlphaから取得した答えを表示します。英語と日本語に対応し、中継サーバーは使いません。

非公式のTweakです。Wolfram、Apple、AssistantXの作者とは関係ありません。

## 動作環境

- 脱獄済みiOS 6
- [AssistantX](https://github.com/ObscureMosquito/AssistantX) 1.3.2以降
- `libssl1.1.1`と`ca-certificates`（`https://apt.bingner.com/`で配布されています）
- 自分で取得したWolframAlphaのAppID（無料）

iPhone 5（iOS 6.1.4）とAssistantX 1.3.2で確認しています。日本語はSiriから使えることを確認しました。英語は同じ端末でプラグインを直接動かして確認しており、英語のSiriに話しかける確認はまだです。[AssistantX Japanese](https://github.com/shima0625/AssistantX-Japanese)は不要ですが、一緒に使えます。

## AppIDの取得

WolframAlphaに質問を送るための、無料の利用キーです。iOS 6のSafariではサイトを開けないため、パソコンか新しいスマートフォンで操作します。

1. [developer.wolframalpha.com](https://developer.wolframalpha.com/)を開き、Wolfram IDでサインインします。持っていなければ作成します。
2. 「Get an AppID」を押します。
3. 名前と説明を英語で入力します。例：`Siri Card`、`Personal, non-commercial use on my own iPhone.`
4. APIの種類に**Full Results API**を選びます。ほかの種類では動きません。
5. 表示されたAppIDを控えます。

無料で使えるのは非商用で、月2,000回までです。AppIDは他人と共有しないでください。画面や条件は変わることがあります。[公式の説明](https://products.wolframalpha.com/api/documentation?scrollTo=getting-started)も参照してください。

## 導入

1. [Releases](https://github.com/shima0625/AssistantX-Wolfram/releases)からdebを取得し、端末でインストールしてリスプリングします。
2. 「設定」→「WolframAlpha」にAppIDを入力し、改行キーを押します。
3. AssistantXの「Server → Address」を空欄、「Server Options → Use This Device」を「When the Server Fails」に設定します。「Always Answer on This Device」と「Plugins」でWolframAlpha Cardをオンにします。

聞き取りはAppleのサーバーが行います。

## 使い方

- 「富士山の高さは」「フランスの人口は」「東京から大阪までの距離は」
- 「10マイルは何キロ」「100ドルは何円」
- 「バナナのカロリー」「鉄の融点は」「次の日食はいつ」「アインシュタインって誰」
- 「144の平方根は」
- 「ウルフラムで〇〇」

天気はAssistantXのWeatherプラグインが先に答え、受け付けなかった質問だけをWolframAlphaに送ります。場所を言わないときは、WolframAlphaがネット回線（IPアドレス）から推定した場所の天気になります。iPhoneの現在地は送りません。株価、予定、電話などの質問は送りません。答えが見つからないときや時間切れのときは、通常のSiriに戻ります。カード下部のWolframAlphaのロゴから、その答えの結果ページを開きます（iOS 6のSafariでは表示できないことがあります）。

簡単な計算は端末内で行い、同じカードに表示します。この答えはWolframAlphaのものではなく、AppIDも通信も不要です。

## 設定

| 項目 | 内容 |
| --- | --- |
| AppID | 取得したAppID |
| 答えを日本語にする | 訳せる項目を日本語にします。訳せない項目は元の英語画像のまま表示します。オフにすると、すべて元の画像になります |
| 待ち時間 | 5・10・15・20秒。15秒と20秒は、Siriが待てるかを確認していません |

## 送信される情報と規約

質問文とAppIDはWolframAlphaへ、日本語の質問に含まれる名前と答えの中の固有名詞はWikipediaへ送ります。AppIDは端末の設定に保存します。取得した画像は、次の質問のときに削除します。

このTweakはWolframAlphaのサイトにアクセスします。[WolframAlphaの利用規約](https://www.wolframalpha.com/termsofuse/)と[APIの利用規約](https://products.wolframalpha.com/api/termsofuse)に従って利用してください。

> Results and information from this site are not a certified or definitive source of information that can be relied on for legal, financial, medical, life-safety or any other critical purposes.

日本語表示は、このTweakが機械的に置き換えたものです。正確な内容は元の画像か結果ページで確認してください。

## ビルド

TheosのLinux用iPhoneツールチェーン、iPhoneOS 5.1 SDK、`curl`、`dpkg-deb`を使用します。`bash build.sh`を実行すると、`build/`にdebが生成されます。AssistantXのプラグインSDKは、このとき[元のリポジトリ](https://github.com/ObscureMosquito/AssistantX)から取得します。

## ライセンス

[MIT License](LICENSE)です。対象外のものは[出典とライセンス](THIRD_PARTY_NOTICES.md)に記載しています。
