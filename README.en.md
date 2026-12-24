# AssistantX Wolfram

[日本語](README.md)

> [!CAUTION]
> **This tweak is developed by vibe coding with generative AI. Parts of the code and documents are AI-generated.**

Brings WolframAlpha answers back to Siri on iOS 5 to 7. Answers are fetched from today's WolframAlpha and shown on the dedicated card that is still part of iOS. English and Japanese are supported. No relay server is involved.

This is an unofficial tweak. It is not affiliated with Wolfram, Apple or the author of AssistantX.

## Requirements

- Jailbroken iOS 5 to 7 (32-bit and 64-bit)
- [AssistantX](https://github.com/ObscureMosquito/AssistantX) 1.3.2 or later
- Your own WolframAlpha AppID (free)

Tested through Siri in English and Japanese on an iPhone 5 (iOS 6.1.4) with AssistantX 1.3.2. **iOS 5 and iOS 7 (32-bit and 64-bit) have not been tested on a device.** Where the card cannot be made, the answer is shown as text.

## Getting an AppID

The AppID is a free key for sending questions to WolframAlpha. Safari on these versions of iOS may be unable to open the site, so use a computer or a newer phone.

1. Open [developer.wolframalpha.com](https://developer.wolframalpha.com/) and sign in with a Wolfram ID, or create one.
2. Click "Get an AppID".
3. Enter a name and a description, for example `Siri Card` and `Personal, non-commercial use on my own iPhone.`
4. Choose **Full Results API**. The other types do not work.
5. Note the AppID that is shown.

Free use is non-commercial and limited to 2,000 calls per month. Do not share your AppID. The site and its conditions may change; see also the [official guide](https://products.wolframalpha.com/api/documentation?scrollTo=getting-started).

## Installation

1. Download the deb from [Releases](https://github.com/shima0625/AssistantX-Wolfram/releases), install it on the device and respring.
2. Open Settings → WolframAlpha, type the AppID and press return.
3. In AssistantX, leave Server → Address empty and set Server Options → Use This Device to "When the Server Fails". Turn on WolframAlpha Card under "Always Answer on This Device" and "Plugins".

Apple's server does the speech recognition.

## Usage

- "How tall is Mount Fuji?", "What's the population of France?", "How far is it from Tokyo to Osaka?"
- "Convert 10 miles to kilometers"
- "How many calories are in a banana?", "Define mitosis", "When is the next solar eclipse?", "Who was Albert Einstein?"
- "What is the square root of 144?"
- "Wolfram ..." followed by any question

AssistantX's Weather plugin is asked about the weather first; only questions it does not take are sent to WolframAlpha. Without a place name, WolframAlpha estimates the location from your IP address. The device's location is not sent. Stocks, calendar, calls and similar requests are not sent. If there is no answer, or the time limit passes, Siri answers as usual. The WolframAlpha logo at the bottom of the card opens the result page for that answer (the built-in Safari may be unable to display it).

Simple arithmetic is calculated on the device and shown on the same card. Those answers do not come from WolframAlpha and need neither an AppID nor a connection.

## Settings

| Setting | Meaning |
| --- | --- |
| AppID | Your AppID |
| Answers in Japanese | For Siri in Japanese only. Sections that cannot be translated keep their original picture. When off, every section is the original picture |
| Time limit | 5, 10, 15 or 20 seconds. Whether Siri waits for 15 or 20 seconds has not been confirmed |

## Data sent and terms

Questions and your AppID are sent to WolframAlpha. With Siri in Japanese, names in the question and proper nouns in the answer are looked up on Wikipedia. The AppID is stored in the device's settings. Downloaded pictures are deleted at the next question.

This tweak accesses the WolframAlpha website. Follow the [WolframAlpha terms of use](https://www.wolframalpha.com/termsofuse/) and the [API terms of use](https://products.wolframalpha.com/api/termsofuse).

> Results and information from this site are not a certified or definitive source of information that can be relied on for legal, financial, medical, life-safety or any other critical purposes.

## Building

You need the Theos iPhone toolchain for Linux, the iPhoneOS 5.1 SDK (armv7), the iPhoneOS 7.0 SDK (arm64, from Xcode 5.0.2), `curl` and `dpkg-deb`. Run `bash build.sh`; the deb is written to `build/`. The build downloads the AssistantX plugin SDK, Mbed TLS and the root certificates from their publishers.

## License

[MIT License](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for what it does not cover.
