#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/Android-App/MobiInfer-Android"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
curl -fLsS https://github.com/IPADS-SAI/Mobiinfer-Android/releases/download/v0.5.9/MobiInfer-Android-v0.5.9.apk -o "$tmp/base.apk"
echo "b5a247f94b85b9a276f6fa2ab6c72319b2205b6d57d019b40f63428d921b9523  $tmp/base.apk" | sha256sum -c -
unzip -q "$tmp/base.apk" 'lib/arm64-v8a/*' -d "$tmp"
mkdir -p app/src/main/jniLibs
cp -R "$tmp/lib/arm64-v8a" app/src/main/jniLibs/
../../x14-core.sh
../../hybrid-native.sh
./gradlew :app:assembleRelease "$@"
