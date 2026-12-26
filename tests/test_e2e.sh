#!/usr/bin/env bash
set -euo pipefail

BIN="./build/zevqir"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "=== E2E 1: CLI version & help ==="
[[ "$("$BIN" --version)" == "Zevqir v2.0.0" ]]
[[ "$("$BIN" -v)" == "Zevqir v2.0.0" ]]
"$BIN" --help | grep -q "dump-tokens"

echo "=== E2E 2: run hello.zvk ==="
OUT="$("$BIN" run examples/hello.zvk)"
[[ "$OUT" == "Halo, Akmal" ]]

echo "=== E2E 3: dump-tokens, dump-ast, check, fmt ==="
"$BIN" --dump-tokens examples/hello.zvk | grep -q "TOKEN_LET"
"$BIN" --dump-ast examples/hello.zvk | grep -q "VarDecl"
"$BIN" check examples/hello.zvk | grep -q "\[OK\]"
"$BIN" fmt examples/hello.zvk | grep -q "println"

echo "=== E2E 4: interactive stdin + switch + loop + try/catch (calculator_cli.zvk) ==="
CALC_OUT="$(printf '+\n10\n5\n/\n8\n0\nq\n' | "$BIN" run examples/calculator_cli.zvk)"
echo "$CALC_OUT" | grep -q "Hasil: 15.0"
echo "$CALC_OUT" | grep -q "division by zero"
echo "$CALC_OUT" | grep -q "Selesai."

echo "=== E2E 5: REPL interactive session ==="
REPL_OUT="$(printf 'let a = 10\nlet b = a * 2 + 5\nb\n.type b\n.vars\n10 / 0\na\n.clear\n.exit\n' | "$BIN" repl 2>&1)"
echo "$REPL_OUT" | grep -q "25"
echo "$REPL_OUT" | grep -q "b : int"
echo "$REPL_OUT" | grep -q "division by zero"
echo "$REPL_OUT" | grep -q "session cleared"

echo "=== E2E 6: sample_suite.zvk (zevqir test) ==="
TEST_OUT="$("$BIN" test tests/sample_suite.zvk)"
echo "$TEST_OUT" | grep -q "Summary: 3 passed, 0 failed"

echo "=== E2E 7: fn recursion, array, map, stdlib, struct, json, fs, try/finally ==="
cat <<'EOF' > "$TMP/full.zvk"
fn fact(n: int) -> int {
  if (n <= 1) { return 1; }
  return n * fact(n - 1);
}
let arr = [10, 20, 30];
push(arr, 40);
let m = {"name": "Akmal", "role": "dev"};
let obj = json_parse("{\"ok\":true,\"items\":[1,2]}");
struct Counter {
  val: int;
  fn inc(self, d: int) -> int {
    self.val = self.val + d;
    return self.val;
  }
}
let c = Counter { val: 5 };
let res = c.inc(7);
println("fact:", fact(5), "arr:", len(arr), "pop:", pop(arr));
println("map:", m["name"], "has:", has(m, "role"), "keys:", len(keys(m)));
println("str:", str_upper(str_trim("  zevqir  ")), "sqrt:", math_sqrt(16));
println("json:", json_stringify(obj));
println("struct:", res, c.val);
try {
  let x = 1 / 0;
  println(x);
} catch (e) {
  println("caught:", e["kind"]);
} finally {
  println("finally: ok");
}
EOF
FULL_OUT="$("$BIN" run "$TMP/full.zvk")"
echo "$FULL_OUT" | grep -q "fact: 120 arr: 4 pop: 40"
echo "$FULL_OUT" | grep -q "map: Akmal has: true keys: 2"
echo "$FULL_OUT" | grep -q "str: ZEVQIR sqrt: 4.0"
echo "$FULL_OUT" | grep -q 'json: {"items":\[1,2\],"ok":true}'
echo "$FULL_OUT" | grep -q "struct: 12 12"
echo "$FULL_OUT" | grep -q "caught: RUNTIME"
echo "$FULL_OUT" | grep -q "finally: ok"

echo "=== E2E 8: modules & circular import detection ==="
cat <<'EOF' > "$TMP/helper.zvk"
fn double_it(x: int) -> int { return x * 2; }
EOF
cat <<'EOF' > "$TMP/main_mod.zvk"
import "helper.zvk";
println("mod:", double_it(21));
EOF
[[ "$("$BIN" run "$TMP/main_mod.zvk")" == "mod: 42" ]]

cat <<'EOF' > "$TMP/cyc_a.zvk"
import "cyc_b.zvk";
EOF
cat <<'EOF' > "$TMP/cyc_b.zvk"
import "cyc_a.zvk";
EOF
CYC_OUT="$("$BIN" run "$TMP/cyc_a.zvk" 2>&1 || true)"
if echo "$CYC_OUT" | grep -q "circular import"; then
  echo "[OK] circular import detected"
else
  echo "[ERR] circular import NOT detected: $CYC_OUT"
  exit 1
fi

echo "=== E2E 9: fs_* and .env ==="
cat <<'EOF' > "$TMP/test.env"
PORT=9090
APP_NAME="Zevqir"
EOF
cat <<EOF > "$TMP/fs_env.zvk"
env_load("$TMP/test.env");
fs_write("$TMP/out.txt", "hello fs");
println(env_get("APP_NAME", "x"), env_get("PORT", "8080"), fs_exists("$TMP/out.txt"), fs_read("$TMP/out.txt"));
EOF
FS_OUT="$(PORT=7777 "$BIN" run "$TMP/fs_env.zvk")"
[[ "$FS_OUT" == "Zevqir 7777 true hello fs" ]]

echo "=== E2E 10: bytecode VM (--vm) ==="
cat <<'EOF' > "$TMP/vm.zvk"
println("vm:", 2 + 3 * 4);
EOF
VM_OUT="$("$BIN" run "$TMP/vm.zvk" --vm)"
[[ "$VM_OUT" == "vm: 14" ]]

echo "=== E2E 11: live HTTP server (.zvk handlers, params, query, JSON, 405, /_debug, SIGTERM) ==="
"$BIN" run examples/api.zvk --debug > "$TMP/http.log" 2>&1 &
SRV_PID=$!
sleep 0.6

H_RES="$(curl -sS http://127.0.0.1:18080/health)"
echo "$H_RES" | grep -q '"version":"2.0.0"'

U_RES="$(curl -sS 'http://127.0.0.1:18080/users/42?role=admin')"
echo "$U_RES" | grep -q '"id":"42"'
echo "$U_RES" | grep -q '"role":"admin"'

P_CODE="$(curl -sS -o "$TMP/post.out" -w '%{http_code}' -X POST -H 'Content-Type: application/json' -d '{"name":"Budi"}' http://127.0.0.1:18080/users)"
[[ "$P_CODE" == "201" ]]
grep -q '"name":"Budi"' "$TMP/post.out"

BAD_CODE="$(curl -sS -o /dev/null -w '%{http_code}' -X POST -H 'Content-Type: application/json' -d '{bad}' http://127.0.0.1:18080/users)"
[[ "$BAD_CODE" == "400" ]]

M405_CODE="$(curl -sS -o /dev/null -w '%{http_code}' -X POST http://127.0.0.1:18080/health)"
[[ "$M405_CODE" == "405" ]]

DBG_RES="$(curl -sS 'http://127.0.0.1:18080/_debug?a=1')"
echo "$DBG_RES" | grep -q '"path":"/_debug"'

kill -TERM "$SRV_PID"
wait "$SRV_PID" || true
grep -q "Shutdown signal received" "$TMP/http.log"

echo "=== E2E 12: --max-steps guard ==="
cat <<'EOF' > "$TMP/inf.zvk"
while (true) { let x = 1; }
EOF
INF_OUT="$("$BIN" run "$TMP/inf.zvk" --max-steps 200 2>&1 || true)"
if echo "$INF_OUT" | grep -q "exceeded max execution steps"; then
  echo "[OK] max-steps guard triggered"
else
  echo "[ERR] max-steps guard FAILED: $INF_OUT"
  exit 1
fi

echo "[OK] ALL 12 E2E SUITES PASSED!"
