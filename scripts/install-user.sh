#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ -z "${HOME:-}" ]]; then
    echo "HOME is not set; cannot choose a user install directory." >&2
    exit 1
fi

BUILD_DIR="${SOUNDLY_BUILD_DIR:-${ROOT_DIR}/build}"
INSTALL_PREFIX="${SOUNDLY_INSTALL_PREFIX:-${HOME}/.local}"

for tool in cmake ninja; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Missing required build tool: $tool" >&2
        exit 1
    fi
done

echo "==> Building Soundly"
echo "    Build directory:   $BUILD_DIR"
echo "    Install directory: $INSTALL_PREFIX"

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
    -DBUILD_TESTING=ON

cmake --build "$BUILD_DIR" --parallel 2
ctest --test-dir "$BUILD_DIR" --output-on-failure

echo "==> Installing application files"
cmake --install "$BUILD_DIR"

if command -v update-desktop-database >/dev/null 2>&1; then
    update-desktop-database "$INSTALL_PREFIX/share/applications" || true
fi

if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "$INSTALL_PREFIX/share/applications/soundly.desktop"
fi

echo
echo "Soundly is installed as a desktop application."
echo "Launcher: $INSTALL_PREFIX/share/applications/soundly.desktop"
echo "Binary:   $INSTALL_PREFIX/bin/soundly"
echo
echo "Open Noctalia Launcher (Super+Space), search for: Soundly"
echo "The desktop entry uses Terminal=false; no terminal window is opened."
