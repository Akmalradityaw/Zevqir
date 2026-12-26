#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/zevqir}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

cat <<'EOF' > "$TMP/warn.zvk"
let tmp = 10;
let _ok = 20;
fn main() {
  return;
  let dead = 1;
}
EOF

OUT="$("$BIN" check --json "$TMP/warn.zvk")"
echo "$OUT" | python3 -m json.tool > /dev/null
echo "$OUT" | grep -q "LINT_UNUSED_VAR"
echo "$OUT" | grep -q "LINT_UNREACHABLE"
if echo "$OUT" | grep -q "_ok"; then
  echo "[ERR] _ok should be suppressed"
  exit 1
fi

if "$BIN" check --deny-warnings "$TMP/warn.zvk" > /dev/null 2>&1; then
  echo "[ERR] --deny-warnings should exit non-zero"
  exit 1
fi

# Syntax error containing double quote must produce valid JSON under --json
printf 'let s = "unterminated\n' > "$TMP/syn_quote.zvk"
SYN_OUT="$("$BIN" check --json "$TMP/syn_quote.zvk" || true)"
echo "$SYN_OUT" | python3 -m json.tool > /dev/null
echo "$SYN_OUT" | grep -q "SYNTAX"

echo "[OK] test_lint passed (unused, unreachable, _ suppress, --json, syntax JSON escape, --deny-warnings)"
