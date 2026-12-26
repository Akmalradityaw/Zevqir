#!/bin/sh
set -eu

DIR="$(cd "$(dirname "$0")" && pwd)"
PREFIX="${1:-}"

if [ -z "$PREFIX" ]; then
    if [ -w /usr/local/bin ]; then
        PREFIX="/usr/local/bin"
    else
        PREFIX="$HOME/.local/bin"
    fi
fi

mkdir -p "$PREFIX"
cp "$DIR/zevqir" "$PREFIX/zevqir"
chmod +x "$PREFIX/zevqir"

echo "[OK] Installed zevqir to $PREFIX/zevqir"
case ":$PATH:" in
    *":$PREFIX:"*) ;;
    *) echo "[WARN] Add $PREFIX to your PATH: export PATH=\"$PREFIX:\$PATH\"" ;;
esac
