#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/zevqir}"
TMP="$(mktemp -d)"
trap 'kill "${SRV_PID:-}" 2>/dev/null || true; rm -rf "$TMP"' EXIT

cat <<'EOF' > "$TMP/mw.zvk"
fn auth(req) -> map {
  if (req["path"] == "/secret" && !has(req["headers"], "x-api-key")) {
    return {"status": 401, "body": {"ok": false, "error": "unauthorized"}};
  }
  return {};
}
fn add_hdr(req, res) -> map {
  if (req["path"] == "/crlf") {
    return {"status": 200, "body": {"ok": true}, "headers": {"X-Bad": "a\r\nb"}};
  }
  let st: int = has(res, "status") ? res["status"] : 200;
  let bd = has(res, "body") ? res["body"] : res;
  return {"status": st, "body": bd, "headers": {"X-Powered-By": "Zevqir"}};
}
fn secret_ok(req) -> map {
  let sid: string = has(req["cookies"], "sid") ? req["cookies"]["sid"] : "none";
  return {"ok": true, "sid": sid, "key": req["headers"]["x-api-key"]};
}
fn crlf_route(req) -> map {
  return {"ok": true};
}
http_cors("https://example.com");
http_use("before", "auth");
http_use("after", "add_hdr");
http_route("GET", "/secret", "secret_ok");
http_route("GET", "/crlf", "crlf_route");
http_serve(18082);
EOF

"$BIN" run "$TMP/mw.zvk" > "$TMP/srv.log" 2>&1 &
SRV_PID=$!
sleep 0.5

C401="$(curl -sS -o /dev/null -w '%{http_code}' http://127.0.0.1:18082/secret)"
[[ "$C401" == "401" ]]

HDRS="$(curl -sS -i -H 'X-Api-Key: devkey' -H 'Cookie: sid=abc123; theme=dark' http://127.0.0.1:18082/secret)"
echo "$HDRS" | grep -qi "X-Powered-By: Zevqir"
echo "$HDRS" | grep -qi "Access-Control-Allow-Origin: https://example.com"
echo "$HDRS" | grep -q '"sid":"abc123"'
echo "$HDRS" | grep -q '"key":"devkey"'

COPT="$(curl -sS -o /dev/null -w '%{http_code}' -X OPTIONS http://127.0.0.1:18082/secret)"
[[ "$COPT" == "204" ]]

CCRLF="$(curl -sS -o /dev/null -w '%{http_code}' http://127.0.0.1:18082/crlf)"
[[ "$CCRLF" == "500" ]]

kill -TERM "$SRV_PID"
wait "$SRV_PID" || true
SRV_PID=""
grep -q "Shutdown signal received" "$TMP/srv.log"
echo "[OK] test_http_mw passed (401/200/cookies/headers/CORS/OPTIONS/CRLF)"
