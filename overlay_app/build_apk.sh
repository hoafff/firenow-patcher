#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
APP_DIR="$ROOT_DIR/overlay_app"
SDK_DIR="$ROOT_DIR/.sdk"
BT_DIR="$(echo "$SDK_DIR"/bt/android-*)"
ANDROID_JAR="$(echo "$SDK_DIR"/p30/android-*/android.jar)"
OUT_DIR="$ROOT_DIR/build/apk_work"
FINAL_APK="$ROOT_DIR/build/FNPPanel-v4.6.1.apk"
KEYSTORE="$APP_DIR/fnp_local.keystore"

AAPT2="$BT_DIR/aapt2"
D8="$BT_DIR/d8"
ZIPALIGN="$BT_DIR/zipalign"
APKSIGNER="$BT_DIR/apksigner"

for tool in "$AAPT2" "$D8" "$ZIPALIGN" "$APKSIGNER" "$ANDROID_JAR"; do
    if [ ! -e "$tool" ]; then
        echo "Missing SDK tool: $tool" >&2
        exit 1
    fi
done

rm -rf "$OUT_DIR"
mkdir -p "$OUT_DIR/res_flat" "$OUT_DIR/gen" "$OUT_DIR/classes" "$OUT_DIR/dex"

# 1. Compile & link Android resources -> base unsigned APK + R.java
"$AAPT2" compile --dir "$APP_DIR/res" -o "$OUT_DIR/res_flat/res.zip"
"$AAPT2" link \
    -o "$OUT_DIR/base.apk" \
    -I "$ANDROID_JAR" \
    --manifest "$APP_DIR/AndroidManifest.xml" \
    --java "$OUT_DIR/gen" \
    --min-sdk-version 26 \
    --target-sdk-version 30 \
    "$OUT_DIR/res_flat/res.zip"

# 2. Compile Java sources targeting Java 8 bytecode (Android 11 ART native)
find "$APP_DIR/src" "$OUT_DIR/gen" -name "*.java" > "$OUT_DIR/sources.txt"
javac -source 8 -target 8 -encoding UTF-8 -Xlint:all,-options \
    -cp "$ANDROID_JAR" \
    -d "$OUT_DIR/classes" \
    @"$OUT_DIR/sources.txt"

# 3. Convert class files to DEX
(cd "$OUT_DIR/classes" && jar cf "$OUT_DIR/classes.jar" .)
"$D8" --min-api 26 --lib "$ANDROID_JAR" --output "$OUT_DIR/dex" "$OUT_DIR/classes.jar"

# 4. Pack classes.dex into APK (uncompressed ZIP_STORED for fast ART mmap)
python3 -c '
import zipfile, sys
with zipfile.ZipFile(sys.argv[1], "a") as z:
    z.write(sys.argv[2], "classes.dex", compress_type=zipfile.ZIP_STORED)
' "$OUT_DIR/base.apk" "$OUT_DIR/dex/classes.dex"

# 5. Zipalign
"$ZIPALIGN" -f -p 4 "$OUT_DIR/base.apk" "$OUT_DIR/aligned.apk"

# 6. Generate local signing keystore once if missing
if [ ! -f "$KEYSTORE" ]; then
    keytool -genkeypair -v \
        -keystore "$KEYSTORE" \
        -alias fnp_local \
        -keyalg RSA -keysize 2048 -validity 10000 \
        -storepass fnp123456 -keypass fnp123456 \
        -dname "CN=LocalTileUtil, O=Local, C=VN" >/dev/null 2>&1
fi

# 7. Sign with APK Signature Scheme v1+v2+v3 and verify
"$APKSIGNER" sign \
    --ks "$KEYSTORE" \
    --ks-key-alias fnp_local \
    --ks-pass pass:fnp123456 \
    --key-pass pass:fnp123456 \
    --out "$FINAL_APK" \
    "$OUT_DIR/aligned.apk"

"$APKSIGNER" verify --verbose "$FINAL_APK" >/dev/null
ls -lh "$FINAL_APK"
echo "Built & signed APK: $FINAL_APK"
