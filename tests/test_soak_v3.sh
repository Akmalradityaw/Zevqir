#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/zevqir}"
bash tests/test_http_mw.sh "$BIN"
bash tests/test_http_concurrent.sh "$BIN"
bash tests/test_vm_parity.sh "$BIN"
"$BIN" test tests/test_stdlib_v24.zvk
bash tests/test_lint.sh "$BIN"
bash tests/test_pkg.sh
bash tests/test_v29.sh "$BIN"
python3 tests/test_lsp.py "$BIN" lsp
# ReDoS budget guard check
REDOS_OUT="$(TMPF=$(mktemp --suffix=.zvk); trap 'rm -f "$TMPF"' EXIT; printf 'regex_match("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaab", "a*a*a*a*a*a*a*a*c");\n' > "$TMPF"; "$BIN" run "$TMPF" 2>&1 || true)"
echo "$REDOS_OUT" | grep -q "regex step budget exceeded"
echo "[OK] regex step budget guard triggered"
echo "[OK] ALL v3.0.0 RELEASE SUITES PASSED!"
