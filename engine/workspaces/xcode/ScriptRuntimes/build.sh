#!/bin/sh
set -eu

# Xcode launched from Finder does not inherit a login shell's PATH.
export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"
cmake=${DORIAX_CMAKE:-cmake}
if ! command -v "$cmake" > /dev/null 2>&1; then
    echo 'error: Doriax script runtimes require CMake 3.20+. Install it or set DORIAX_CMAKE to its executable path.' >&2
    exit 1
fi

case "$PLATFORM_NAME" in
    macosx)
        system=Darwin
        generator='Unix Makefiles'
        deployment_target=$MACOSX_DEPLOYMENT_TARGET
        ;;
    iphoneos|iphonesimulator)
        system=iOS
        generator='Xcode'
        deployment_target=$IPHONEOS_DEPLOYMENT_TARGET
        ;;
    *)
        echo "error: Unsupported SDK platform for Doriax script runtimes: $PLATFORM_NAME" >&2
        exit 1
        ;;
esac

# Forward the outer build's SDK, configuration, and architectures to both static libraries.
architectures=$(printf '%s' "${ARCHS:?}" | tr ' ' ';')
build_dir="$TARGET_TEMP_DIR/ScriptRuntimes/$PLATFORM_NAME"
archive_root="$BUILT_PRODUCTS_DIR/DoriaxScriptRuntimes"
archive_dir="$archive_root/$CONFIGURATION"
cmake_archive_dir="$archive_root/\$<CONFIG>"
"$cmake" -S "$SRCROOT/ScriptRuntimes" -B "$build_dir" -G "$generator" \
    "-DCMAKE_SYSTEM_NAME=$system" \
    "-DCMAKE_C_COMPILER=$(xcrun --find clang)" \
    "-DCMAKE_OSX_SYSROOT=$SDKROOT" \
    -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
    "-DCMAKE_OSX_ARCHITECTURES=$architectures" \
    "-DCMAKE_OSX_DEPLOYMENT_TARGET=$deployment_target" \
    "-DCMAKE_BUILD_TYPE=$CONFIGURATION" \
    "-DCMAKE_ARCHIVE_OUTPUT_DIRECTORY=$cmake_archive_dir"
"$cmake" --build "$build_dir" --config "$CONFIGURATION" --target pocketpy mruby --parallel "$(sysctl -n hw.ncpu)"
for archive in "$archive_dir/libpocketpy.a" "$archive_dir/libmruby.a"; do
    if [ ! -f "$archive" ]; then
        echo "error: Doriax script runtime archive was not produced: $archive" >&2
        find "$archive_root" -maxdepth 3 -print >&2
        exit 1
    fi
done
