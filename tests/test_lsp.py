#!/usr/bin/env python3
import json
import subprocess
import sys

def send(proc, obj):
    body = json.dumps(obj).encode("utf-8")
    proc.stdin.write(f"Content-Length: {len(body)}\r\n\r\n".encode("ascii") + body)
    proc.stdin.flush()

def recv(proc):
    cl = 0
    while True:
        line = proc.stdout.readline()
        if not line:
            return None
        if line in (b"\r\n", b"\n"):
            break
        if line.lower().startswith(b"content-length:"):
            cl = int(line.split(b":", 1)[1].strip())
    return json.loads(proc.stdout.read(cl).decode("utf-8"))

def main():
    cmd = sys.argv[1:] if len(sys.argv) > 1 else ["./build/zevqir", "lsp"]
    p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    send(p, {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {}})
    init = recv(p)
    assert init["result"]["capabilities"]["completionProvider"] is not None
    assert "signatureHelpProvider" not in init["result"]["capabilities"], init

    # Open doc with a syntax error -> expect diagnostic
    send(p, {"jsonrpc": "2.0", "method": "textDocument/didOpen", "params": {
        "textDocument": {"uri": "file:///test.zvk", "languageId": "zevqir", "version": 1,
                         "text": "let alamat = \"Rogojampi\""}
    }})
    diag_err = recv(p)
    assert len(diag_err["params"]["diagnostics"]) == 1, diag_err

    # Fix syntax error -> expect 0 diagnostics
    good_text = "let alamat: string = \"Rogojampi\";\nfn greet(x: string) -> void { println(x); }\nprintln(alamat);\n"
    send(p, {"jsonrpc": "2.0", "method": "textDocument/didChange", "params": {
        "textDocument": {"uri": "file:///test.zvk", "version": 2},
        "contentChanges": [{"text": good_text}]
    }})
    diag_ok = recv(p)
    assert len(diag_ok["params"]["diagnostics"]) == 0, diag_ok

    # Completion must include declared variable 'alamat' and function 'greet'
    send(p, {"jsonrpc": "2.0", "id": 2, "method": "textDocument/completion", "params": {
        "textDocument": {"uri": "file:///test.zvk"}, "position": {"line": 2, "character": 9}
    }})
    comp = recv(p)
    labels = {item["label"] for item in comp["result"]}
    assert "alamat" in labels and "greet" in labels and "println" in labels and "string" in labels

    # Hover & definition on 'alamat' at line 2 col 9
    send(p, {"jsonrpc": "2.0", "id": 3, "method": "textDocument/hover", "params": {
        "textDocument": {"uri": "file:///test.zvk"}, "position": {"line": 2, "character": 9}
    }})
    hov = recv(p)
    assert "let alamat" in hov["result"]["contents"]["value"], hov

    send(p, {"jsonrpc": "2.0", "id": 4, "method": "textDocument/definition", "params": {
        "textDocument": {"uri": "file:///test.zvk"}, "position": {"line": 2, "character": 9}
    }})
    defn = recv(p)
    assert defn["result"]["range"]["start"]["line"] == 0, defn

    send(p, {"jsonrpc": "2.0", "id": 6, "method": "textDocument/documentSymbol", "params": {
        "textDocument": {"uri": "file:///test.zvk"}
    }})
    syms = recv(p)
    assert any(s["name"] == "greet" for s in syms["result"]), syms

    send(p, {"jsonrpc": "2.0", "id": 7, "method": "textDocument/formatting", "params": {
        "textDocument": {"uri": "file:///test.zvk"}
    }})
    fmt = recv(p)
    assert len(fmt["result"]) == 1, fmt

    send(p, {"jsonrpc": "2.0", "id": 8, "method": "textDocument/rename", "params": {
        "textDocument": {"uri": "file:///test.zvk"}, "position": {"line": 2, "character": 9}, "newName": "kota"
    }})
    ren = recv(p)
    assert len(ren["result"]["changes"]["file:///test.zvk"]) == 2, ren

    send(p, {"jsonrpc": "2.0", "id": 9, "method": "textDocument/semanticTokens/full", "params": {
        "textDocument": {"uri": "file:///test.zvk"}
    }})
    sem = recv(p)
    assert len(sem["result"]["data"]) > 0, sem

    # Large document (> 4096 bytes rename output) must NOT truncate silently
    big_lines = ["let counter: int = 0;"] + ["counter = counter + 1;" for _ in range(40)]
    big_text = "\n".join(big_lines) + "\n"
    send(p, {"jsonrpc": "2.0", "method": "textDocument/didChange", "params": {
        "textDocument": {"uri": "file:///test.zvk", "version": 3},
        "contentChanges": [{"text": big_text}]
    }})
    big_diag = recv(p)
    assert len(big_diag["params"]["diagnostics"]) == 0, big_diag
    send(p, {"jsonrpc": "2.0", "id": 10, "method": "textDocument/rename", "params": {
        "textDocument": {"uri": "file:///test.zvk"}, "position": {"line": 0, "character": 4}, "newName": "total"
    }})
    big_ren = recv(p)
    assert len(big_ren["result"]["changes"]["file:///test.zvk"]) == 81, len(big_ren["result"]["changes"]["file:///test.zvk"])

    send(p, {"jsonrpc": "2.0", "id": 5, "method": "shutdown", "params": None})
    shut = recv(p)
    assert shut["result"] is None
    send(p, {"jsonrpc": "2.0", "method": "exit"})
    rc = p.wait(timeout=5)
    assert rc == 0, f"lsp exit rc={rc}"
    print("[OK] test_lsp: v2 initialize, diagnostics, completion, hover, definition, symbols, formatting, rename, semanticTokens, shutdown passed")

if __name__ == "__main__":
    main()
