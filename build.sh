#!/bin/bash
# Builds build/com.shima.assistantxwolfram_VERSION_iphoneos-arm.deb
set -eo pipefail; cd "$(dirname "$0")"
V=0.5.0; P=com.shima.assistantxwolfram
THEOS=${THEOS:-$HOME/theos}; B=${BIN:-$THEOS/toolchain/linux/iphone/bin}; SDK=${SDK:-$THEOS/sdks/iPhoneOS5.1.sdk}
[ -f build/sdk/AssistantXPluginSDK.m ] || bash tools/get-sdk.sh
C=("$B/clang" -target armv7-apple-ios5.0 -isysroot "$SDK" -std=gnu99 -fblocks -O2 -Wall -Wno-deprecated-declarations)
"${C[@]}" -include src/compat.h -Ibuild/sdk -Isrc -dynamiclib -framework Foundation -framework CoreGraphics -framework ImageIO \
  -install_name Wolfram.dylib -o build/Wolfram.dylib src/Wolfram.m build/sdk/AssistantXPluginSDK.m
"${C[@]}" -bundle -framework Foundation -framework UIKit -F"$SDK/System/Library/PrivateFrameworks" -framework Preferences -o build/AssistantXWolfram src/Settings.m
"${C[@]}" -framework Foundation -o build/question tests/question.m
"${C[@]}" -include src/compat.h -framework Foundation -o build/plugin tests/plugin.m
for f in Wolfram.dylib AssistantXWolfram question plugin; do "$B/ldid" -S "build/$f"; done
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; chmod 755 "$T"
A="$T/Library/Application Support/AssistantX/Plugins/Wolfram.asxplugin"; S="$T/Library/PreferenceBundles/AssistantXWolfram.bundle"; O="$T/usr/share/doc/$P"
mkdir -p "$A" "$S" "$O" "$T/Library/PreferenceLoader/Preferences" "$T/DEBIAN"
cp -r plugin/* build/Wolfram.dylib "$A"; cp -r settings/{Info.plist,Settings.plist,en.lproj,ja.lproj} build/AssistantXWolfram "$S"
cp settings/entry.plist "$T/Library/PreferenceLoader/Preferences/AssistantXWolfram.plist"; cp LICENSE THIRD_PARTY_NOTICES.md "$O"
cat > "$T/DEBIAN/control" <<EOC
Package: $P
Name: AssistantX Wolfram
Version: $V
Architecture: iphoneos-arm
Description: WolframAlpha answers in Siri on iOS 6, shown on its original card. English and Japanese. Requires your own free AppID. Unofficial.
Maintainer: shima
Author: shima
Homepage: https://github.com/shima0625/AssistantX-Wolfram
Section: Tweaks
Depends: com.skyglow.assistantx (>= 1.3.2), libssl1.1.1, ca-certificates, preferenceloader, firmware (>= 6.0), firmware (<< 7.0)
EOC
find "$T" -type d -exec chmod 755 {} +; find "$T" -type f -exec chmod 644 {} +; chmod 755 "$S/AssistantXWolfram" "$A/Wolfram.dylib"
dpkg-deb --root-owner-group -Zgzip -b "$T" "build/${P}_${V}_iphoneos-arm.deb"
(cd build && sha256sum "${P}_${V}_iphoneos-arm.deb" > "${P}_${V}_iphoneos-arm.deb.sha256")
