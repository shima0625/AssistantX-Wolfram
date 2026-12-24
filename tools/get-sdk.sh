#!/bin/bash
# Downloads the AssistantX plugin SDK from its author's repository. It is not part of this repository.
set -e; cd "$(dirname "$0")/.."; mkdir -p build/sdk
R=https://raw.githubusercontent.com/ObscureMosquito/AssistantX/5a60867f7c04f33393c41ecf836e2ce8e3e00b70/AssistantdX
for f in Core/AXIntent.h Plugin/AXVersion.h Plugin/AssistantXPlugin.h Plugin/AssistantXPluginSDK.h Plugin/AssistantXPluginSDK.m; do
  curl -fsSL "$R/$f" -o "build/sdk/$(basename "$f")"
done
