#!/usr/bin/env bash
# SPDX-FileCopyrightText: Copyright 2024-2026 LSX4 Project
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Package an unsigned iOS .ipa from a built .app bundle.
#
# Usage: package-ios-ipa.sh <LSX4.app> <output.ipa>
#
# The resulting archive is unsigned: installing it on a device requires a
# signing pass (Xcode, AltStore, TrollStore, or a sideloading tool).

set -euo pipefail

APP_PATH="${1:?usage: package-ios-ipa.sh <app-bundle> <output.ipa>}"
OUT_PATH="${2:?usage: package-ios-ipa.sh <app-bundle> <output.ipa>}"

if [ ! -d "$APP_PATH" ]; then
    echo "error: app bundle not found: $APP_PATH" >&2
    exit 1
fi

EXECUTABLE="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$APP_PATH/Info.plist")"
if [ ! -f "$APP_PATH/$EXECUTABLE" ]; then
    echo "error: CFBundleExecutable '$EXECUTABLE' missing from bundle" >&2
    exit 1
fi

WORK_DIR="$(mktemp -d)"
trap 'rm -rf "$WORK_DIR"' EXIT

mkdir -p "$WORK_DIR/Payload"
cp -R "$APP_PATH" "$WORK_DIR/Payload/"

rm -f "$OUT_PATH"
( cd "$WORK_DIR" && zip -qry "$OUT_PATH" Payload )

echo "ipa: $OUT_PATH"
ls -la "$OUT_PATH"
file "$APP_PATH/$EXECUTABLE"
lipo -info "$APP_PATH/$EXECUTABLE" 2>/dev/null || true
