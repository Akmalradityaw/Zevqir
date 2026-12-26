#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/zevqir}"
TMP="$(mktemp -d)"
trap 'kill "${SRV_PID:-}" 2>/dev/null || true; rm -rf "$TMP"' EXIT

cat <<'EOF' > "$TMP/conc.zvk"
fn ping(req) -> map { return {"ok": true, "pong": true}; }
http_route("GET", "/ping", "ping");
http_serve(18083);
EOF

"$BIN" run "$TMP/conc.zvk" > "$TMP/srv.log" 2>&1 &
SRV_PID=$!
sleep 0.5

# Open a slow client that sends partial request and pauses
python3 - <<'PY' &
import socket, time
s = socket.create_connection(("127.0.0.1", 18083), timeout=10)
s.sendall(b"GET /ping HTTP/1.1\r\nHost: x\r\n")
time.sleep(1.2)
s.close()
PY
SLOW_PID=$!

# Send 20 concurrent requests while slow client is open
PIDS=""
for i in $(seq 1 20); do
  curl -sf http://127.0.0.1:18083/ping > "$TMP/r_$i" &
  PIDS="$PIDS $!"
done
for p in $PIDS; do wait "$p"; done
wait "$SLOW_PID" || true

for i in $(seq 1 20); do
  grep -q '"pong":true' "$TMP/r_$i"
done

kill -TERM "$SRV_PID"
wait "$SRV_PID" || true
SRV_PID=""
grep -q "Shutdown signal received" "$TMP/srv.log"
echo "[OK] test_http_concurrent passed (20/20 parallel + slow client)"
