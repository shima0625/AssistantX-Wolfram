#!/bin/bash
# Builds build/com.shima.assistantxwolfram_VERSION_iphoneos-arm.deb
set -eo pipefail; cd "$(dirname "$0")"
V=0.6.0; P=com.shima.assistantxwolfram
THEOS=${THEOS:-$HOME/theos}; B=${BIN:-$THEOS/toolchain/linux/iphone/bin}
# Each slice uses the SDK of its own time; arm64 begins with iOS 7.0 (Xcode 5.0.2).
SDK=${SDK:-$THEOS/sdks/iPhoneOS5.1.sdk}; SDK64=${SDK64:-$THEOS/sdks/iPhoneOS7.0.sdk}
[ -f build/dependencies ] || bash tools/get-dependencies.sh
TLS=(-Isrc -Ibuild/mbedtls/include '-DMBEDTLS_USER_CONFIG_FILE="mbedtls_user_config.h"')
for A in armv7 arm64; do
  if [ $A = armv7 ]; then S=$SDK; T=armv7-apple-ios5.0; else S=$SDK64; T=arm64-apple-ios7.0; fi
  C=("$B/clang" -target $T -isysroot "$S" -std=gnu99 -fblocks -O2 -Wall -Wno-deprecated-declarations -Wl,-dead_strip "${TLS[@]}")
  O=build/$A; mkdir -p $O/tls
  if [ ! -f $O/tls/done ]; then
    printf '%s\n' build/mbedtls/library/*.c src/ms_time.c | xargs -P 6 -I{} sh -c '"$@" -c "$0" -o "'$O'/tls/$(basename "$0" .c).o"' {} \
      "$B/clang" -target $T -isysroot "$S" -std=gnu99 -O2 -fvisibility=hidden "${TLS[@]}"
    touch $O/tls/done
  fi
  "${C[@]}" -include src/compat.h -Ibuild/sdk -dynamiclib -framework Foundation -framework CoreGraphics -framework ImageIO \
    -install_name Wolfram.dylib -o $O/Wolfram.dylib src/Wolfram.m build/sdk/AssistantXPluginSDK.m $O/tls/*.o
  "${C[@]}" -bundle -framework Foundation -framework UIKit -F"$S/System/Library/PrivateFrameworks" -framework Preferences -o $O/AssistantXWolfram src/Settings.m
  "${C[@]}" -framework Foundation -o $O/question tests/question.m $O/tls/*.o
  "${C[@]}" -include src/compat.h -framework Foundation -o $O/plugin tests/plugin.m
done
for f in Wolfram.dylib AssistantXWolfram question plugin; do "$B/lipo" -create build/armv7/$f build/arm64/$f -output build/$f; "$B/ldid" -S build/$f; done
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; chmod 755 "$T"
A="$T/Library/Application Support/AssistantX/Plugins/Wolfram.asxplugin"; S="$T/Library/PreferenceBundles/AssistantXWolfram.bundle"; O="$T/usr/share/doc/$P"
mkdir -p "$A" "$S" "$O" "$T/Library/PreferenceLoader/Preferences" "$T/DEBIAN"
cp -r plugin/* build/Wolfram.dylib build/cacert.pem "$A"; cp -r settings/{Info.plist,Settings.plist,en.lproj,ja.lproj} build/AssistantXWolfram "$S"
cp settings/entry.plist "$T/Library/PreferenceLoader/Preferences/AssistantXWolfram.plist"; cp LICENSE THIRD_PARTY_NOTICES.md "$O"; cp build/mbedtls/LICENSE "$O/LICENSE.mbedtls"
cat > "$T/DEBIAN/control" <<EOC
Package: $P
Name: AssistantX Wolfram
Version: $V
Architecture: iphoneos-arm
Description: WolframAlpha answers in Siri on iOS 5 to 7, shown on its original card. English and Japanese. Requires your own free AppID. Unofficial.
Maintainer: shima
Author: shima
Homepage: https://github.com/shima0625/AssistantX-Wolfram
Section: Tweaks
Depends: com.skyglow.assistantx (>= 1.3.2), preferenceloader, firmware (>= 5.0), firmware (<< 8.0)
EOC
find "$T" -type d -exec chmod 755 {} +; find "$T" -type f -exec chmod 644 {} +; chmod 755 "$S/AssistantXWolfram" "$A/Wolfram.dylib"
dpkg-deb --root-owner-group -Zgzip -b "$T" "build/${P}_${V}_iphoneos-arm.deb"
(cd build && sha256sum "${P}_${V}_iphoneos-arm.deb" > "${P}_${V}_iphoneos-arm.deb.sha256")
