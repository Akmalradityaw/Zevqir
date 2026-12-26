#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/zevqir}"
TMP="$(mktemp -d)"
trap 'kill "${SRV_PID:-}" 2>/dev/null || true; rm -rf "$TMP"' EXIT

cat <<'EOF' > "$TMP/srv.zvk"
/// Returns server greeting.
fn greet(req) -> map { return {"ok": true, "msg": "hi"}; }
/// Echoes posted JSON body.
fn echo(req) -> map { return {"ok": true, "got": req["raw_body"]}; }
http_route("GET", "/greet", "greet");
http_route("POST", "/echo", "echo");
http_serve(18084);
EOF

"$BIN" doc "$TMP/srv.zvk" -o "$TMP/doc.md" | grep -q "2 item"
grep -q "Returns server greeting." "$TMP/doc.md"
grep -q "Echoes posted JSON body." "$TMP/doc.md"

"$BIN" run "$TMP/srv.zvk" > "$TMP/srv.log" 2>&1 &
SRV_PID=$!
sleep 0.5

cat <<'EOF' > "$TMP/cli.zvk"
let g = http_get("http://127.0.0.1:18084/greet");
let p = http_post("http://127.0.0.1:18084/echo", "{\"x\":1}");
println(g["status"], g["body"]);
println(p["status"], p["body"]);
EOF

OUT="$("$BIN" run "$TMP/cli.zvk")"
echo "$OUT" | grep -q '200 {"msg":"hi","ok":true}'
echo "$OUT" | grep -q '200 {"got":"{\\"x\\":1}","ok":true}'

# Reject https:// cleanly in v2.9.0
cat <<'EOF' > "$TMP/https.zvk"
http_get("https://example.com");
EOF
HTTPS_OUT="$("$BIN" run "$TMP/https.zvk" 2>&1 || true)"
if echo "$HTTPS_OUT" | grep -q "TLS"; then
  echo "[OK] https:// cleanly rejected with TLS note"
else
  echo "[ERR] expected TLS message for https://, got: $HTTPS_OUT"
  exit 1
fi

# Reject CRLF injection in URL
cat <<'EOF' > "$TMP/crlf_url.zvk"
http_get("http://127.0.0.1:18084/a\r\nX-Evil: 1");
EOF
CRLF_OUT="$("$BIN" run "$TMP/crlf_url.zvk" 2>&1 || true)"
if echo "$CRLF_OUT" | grep -qi "CRLF"; then
  echo "[OK] CRLF URL rejected"
else
  echo "[ERR] expected CRLF rejection, got: $CRLF_OUT"
  exit 1
fi

kill -TERM "$SRV_PID"
wait "$SRV_PID" || true
SRV_PID=""
echo "[OK] test_v29 passed (http_get, http_post, https reject, docgen)"
