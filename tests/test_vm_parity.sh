#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/zevqir}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

check_parity() {
  local name="$1"
  local code="$2"
  printf '%s\n' "$code" > "$TMP/${name}.zvk"
  local tw vm zbc
  tw="$("$BIN" run "$TMP/${name}.zvk")"
  vm="$("$BIN" run "$TMP/${name}.zvk" --vm)"
  "$BIN" compile "$TMP/${name}.zvk" -o "$TMP/${name}.zbc" > /dev/null
  zbc="$("$BIN" run "$TMP/${name}.zbc")"
  if [[ "$tw" != "$vm" || "$tw" != "$zbc" ]]; then
    echo "[ERR] parity mismatch in $name: tw='$tw' vm='$vm' zbc='$zbc'"
    exit 1
  fi
}

check_parity "p01_arith" 'println(2 + 3 * 4 - 5, 10 / 2, 10 % 3);'
check_parity "p02_float" 'println(1.5 + 2.5, 5 / 2.0);'
check_parity "p03_str" 'println("Zevqir " + "v2.3", str_upper("ok"));'
check_parity "p04_bool" 'println(true && false, false || true, !false);'
check_parity "p05_vars" 'let x = 10; x += 5; x -= 2; println(x);'
check_parity "p06_if" 'let a = 7; if (a > 10) { println("big"); } else if (a > 5) { println("mid"); } else { println("small"); }'
check_parity "p07_ternary" 'let k = 4; println(k % 2 == 0 ? "even" : "odd");'
check_parity "p08_switch" 'let s = 2; switch (s) { case 1: println("one"); break; case 2: println("two"); break; default: println("other"); }'
check_parity "p09_while" 'let i = 0; let acc = 0; while (i < 5) { i += 1; if (i == 3) { continue; } acc += i; } println(acc);'
check_parity "p10_dowhile" 'let n = 0; do { n += 1; } while (n < 3); println(n);'
check_parity "p11_for" 'let t = 0; for (let i = 1; i <= 5; i += 1) { if (i == 4) { break; } t += i; } println(t);'
check_parity "p12_fn_rec" 'fn fact(n: int) -> int { if (n <= 1) { return 1; } return n * fact(n - 1); } println(fact(6));'
check_parity "p13_closure_basic" 'fn make_adder(x: int) -> func { return fn(y: int) -> int { return x + y; }; } let add5 = make_adder(5); println(add5(7), add5(10));'
check_parity "p14_closure_mut" 'fn make_counter() -> func { let n = 0; return fn() -> int { n = n + 1; return n; }; } let c = make_counter(); println(c(), c(), c());'
check_parity "p15_array" 'let a = [1, 2, 3]; a[1] = 20; println(a[0], a[1], len(a));'
check_parity "p16_map" 'let m = {"k": "v", "n": 9}; println(m["k"], m["n"], has(m, "k"));'
check_parity "p17_try" 'try { throw "boom"; } catch (e) { println("caught:", e); } finally { println("fin"); }'
check_parity "p18_divzero" 'try { let x = 1 / 0; println(x); } catch (e) { println("ok_div0"); }'
check_parity "p19_try_ret_fin" 'fn f() -> int { try { return 42; } finally { println("fin_ret"); } } println(f());'
check_parity "p20_try_uncaught_fin" 'try { try { throw "boom2"; } finally { println("inner_fin"); } } catch (e) { println("outer_caught:", e); }'

# Wrong arity on global function in VM/.zbc must fail with TYPE error
printf 'fn add2(a: int, b: int) -> int { return a + b; }\nprintln(add2(1));\n' > "$TMP/bad_arity.zvk"
if "$BIN" run "$TMP/bad_arity.zvk" --vm > /dev/null 2>&1; then
  echo "[ERR] VM should reject wrong arity on global function"
  exit 1
fi

# Corrupt .zbc test
printf 'BAD!\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00' > "$TMP/bad.zbc"
if "$BIN" run "$TMP/bad.zbc" 2>/dev/null; then
  echo "[ERR] corrupt .zbc should fail"
  exit 1
fi

echo "[OK] test_vm_parity passed (20/20 matched + arity check + corrupt .zbc rejected)"
