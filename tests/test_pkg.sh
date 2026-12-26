#!/usr/bin/env bash
set -euo pipefail

BIN="$(cd "$(dirname "$0")/.." && pwd)/build/zevqir"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

cd "$TMP"
mkdir -p mathx
cat <<'EOF' > "$TMP/mathx/lib.zvk"
fn triple(x: int) -> int { return x * 3; }
EOF

"$BIN" init demo_app | grep -q "Created"
cd "$TMP/demo_app"
"$BIN" add mathx --path ../mathx | grep -q "zevqir.lock updated"
"$BIN" pkg list | grep -q "mathx"

cat <<'EOF' > src/main.zvk
import "pkg:mathx";
println("triple:", triple(7));
EOF

RES="$("$BIN" run src/main.zvk)"
[[ "$RES" == "triple: 21" ]]

# Reject path traversal package name
if "$BIN" add ../evil --path ../mathx > /dev/null 2>&1; then
  echo "[ERR] path traversal package name should be rejected"
  exit 1
fi

# Reject quote/newline injection in --path
if "$BIN" add badp --path '../a"b' > /dev/null 2>&1; then
  echo "[ERR] quote in --path should be rejected"
  exit 1
fi

echo "[OK] test_pkg passed (init, add, lock, import pkg:, traversal & quote blocked)"
