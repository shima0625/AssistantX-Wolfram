#!/bin/bash
# Downloads what the build needs but this repository does not contain.
set -e; cd "$(dirname "$0")/.."; mkdir -p build/sdk
# AssistantX plugin SDK
R=https://raw.githubusercontent.com/ObscureMosquito/AssistantX/5a60867f7c04f33393c41ecf836e2ce8e3e00b70/AssistantdX
for f in Core/AXIntent.h Plugin/AXVersion.h Plugin/AssistantXPlugin.h Plugin/AssistantXPluginSDK.h Plugin/AssistantXPluginSDK.m; do
  curl -fsSL "$R/$f" -o "build/sdk/$(basename "$f")"
done
# Mbed TLS and Mozilla's root certificates
M=mbedtls-3.6.8
curl -fsSL "https://github.com/Mbed-TLS/mbedtls/releases/download/$M/$M.tar.bz2" -o build/mbedtls.tar.bz2
curl -fsSL https://curl.se/ca/cacert-2026-12-03.pem -o build/cacert.pem
sha256sum -c <<EOC
bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b  build/mbedtls.tar.bz2
e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12  build/cacert.pem
EOC
rm -rf build/mbedtls; mkdir build/mbedtls; tar -xjf build/mbedtls.tar.bz2 -C build/mbedtls --strip-components=1
touch build/dependencies
