# Arsitektur Teknis Zevqir (`v3.0.0`)

Dokumen ini memetakan arsitektur nyata runtime Zevqir `v3.0.0` berdasarkan `include/` (31 header) dan `src/` (55 file `.c`, total 9.858 LOC).

---

## 1. Diagram Komponen Sistem

```mermaid
flowchart TD
  CLI["CLI Entry (src/main.c, cli.c, cli_dispatch.c)"]
  CLI --> REPL["REPL Interaktif (src/repl.c)"]
  CLI --> LSP["LSP v2 Server (src/lsp.c, lsp_features.c)"]
  CLI --> PKG["Package Manager (src/pkg_toml.c, pkg_cmd.c)"]
  CLI --> LOADER["File Loader (src/file_loader.c)"]

  LOADER --> LEX["Lexer (src/lexer.c, token_util.c)"]
  LEX --> PAR["Parser & AST (src/parser*.c, ast.c)"]

  PAR --> LINT["Static Linter (src/lint.c)"]
  PAR --> DOC["Doc Generator (src/docgen.c)"]
  PAR --> FMT["Formatter (src/fmt.c)"]
  PAR --> EVAL["Tree-Walk Evaluator (src/eval*.c)"]
  PAR --> COMP["Bytecode Compiler (src/bc_compiler*.c)"]

  COMP --> SER["Serializer .zbc (src/bc_serial.c)"]
  SER --> VM["Stack VM (src/vm.c)"]

  EVAL --> VAL["Values, Closure & Arena (value.c, closure.c, array.c, map.c, struct_val.c, arena.c)"]
  VM --> VAL

  EVAL --> STD["Built-ins (io, stdin, std, fs, time, path, match, db)"]
  VM --> STD
  EVAL --> HTTP["HTTP Server & Client (http_*.c)"]
  VM --> HTTP
```

---

## 2. Pipeline Bytecode `.zbc` & Kepemilikan Memori Closure

```mermaid
flowchart LR
  AST["AST Program (ast.c)"] --> BC["bc_compiler.c + bc_compiler_stmt.c"]
  BC --> CHUNK["BcChunk (consts, funcs, files, RLE BcLineRun)"]
  CHUNK --> WR["bc_write_file (28B Header + CRC32)"]
  WR --> DISK["File .zbc (little-endian)"]
  DISK --> RD["bc_read_file (cek magic ZVBC, versi, ukuran, CRC32)"]
  RD --> VM["vm_exec (stack 2048, frames 512, try 128)"]

  subgraph CLOSURE["Ownership Closure (closure.c)"]
    CELL["ZCell (refcount + ZValue)"]
    CL["ZClosure (refcount + ZCapture[] / bc_func_idx)"]
    CL --> CELL
  end

  VM -.->|"OP_CLOSURE / OP_CLOSE_UPVAL"| CLOSURE
  AST -.->|"Tree-Walk AST_FN_EXPR"| CLOSURE
```

Prinsip kepemilikan memori:
- `ZCell` dan `ZClosure` memakai reference counting eksplisit (`zcell_retain`/`zcell_release`, `zclosure_retain`/`zclosure_release`).
- Saat variabel lokal yang ditangkap closure keluar dari scope, VM mengeksekusi `OP_CLOSE_UPVAL` sehingga nilainya tetap hidup di heap sampai seluruh closure pemegangnya dibebaskan.
- `Diagnostic.file` adalah array tetap `char file[256]` (bukan pointer pinjaman) agar aman ketika buffer source atau path dibebaskan lebih dulu.
- Seluruh payload `.zbc` divalidasi CRC32 sebelum `vm_exec()` berjalan, dan `OP_CALL_NAME` memeriksa arity fungsi global untuk mencegah ketidakcocokan stack.

---

## 3. State Machine Event Loop HTTP Non-Blocking (`epoll` / `WSAPoll`)

```mermaid
stateDiagram-v2
  [*] --> ACCEPT : socket masuk
  ACCEPT --> CLOSE : active >= max_conns (kirim 503)
  ACCEPT --> READING : set non-blocking + daftarkan event
  READING --> READING : EAGAIN / WSAEWOULDBLOCK
  READING --> CLOSE : idle > 5000ms atau EOF/error
  READING --> DISPATCH : header + Content-Length lengkap
  DISPATCH --> MIDDLEWARE : route cocok / validasi JSON
  MIDDLEWARE --> WRITING : before short-circuit (status != 0)
  MIDDLEWARE --> HANDLER : lanjut ke fn .zvk
  HANDLER --> WRITING : after middleware + CRLF guard header
  WRITING --> WRITING : partial send (event writable)
  WRITING --> CLOSE : seluruh byte terkirim / error
  CLOSE --> [*] : tutup socket & bebaskan ConnState
```

Pemisahan OS dilakukan di level `Makefile` (hanya satu backend yang ditautkan):
- **Linux / WSL2:** `src/http_loop_linux.c` memakai `epoll_create1`/`epoll_ctl`/`epoll_wait` dan `O_NONBLOCK`.
- **Windows Native:** `src/http_loop_win.c` memakai `WSAPoll` dan `FIONBIO` di atas Winsock2 (`-lws2_32`).
- Logika parsing HTTP (`src/http_parse.c`), routing `:id` (`src/http_router.c`), middleware (`src/http_middleware.c`), dan konstruksi respons (`src/http_server.c`) dipakai bersama oleh kedua platform.

---

## 4. Siklus Hidup LSP v2 (`stdio` JSON-RPC)

```mermaid
sequenceDiagram
  autonumber
  participant E as Editor (Zed / VS Code)
  participant L as src/lsp.c
  participant F as src/lsp_features.c
  participant P as Lexer / Parser / Fmt

  E->>L: initialize (id)
  L-->>E: capabilities (sync, completion, hover, def, symbol, fmt, rename, semanticTokens)
  E->>L: textDocument/didOpen (uri, text)
  L->>P: parser_parse_program()
  L-->>E: textDocument/publishDiagnostics
  E->>L: textDocument/didChange (full text)
  L->>P: parser_parse_program()
  L-->>E: textDocument/publishDiagnostics
  E->>L: textDocument/documentSymbol | formatting | rename | semanticTokens/full
  L->>F: susun JSON dengan LspBuf dinamis (realloc)
  F-->>L: payload JSON utuh
  L-->>E: Content-Length response
  E->>L: shutdown / exit
  L-->>E: result: null & bersihkan LspDoc
```

Catatan penting:
- Pada Windows, `lsp_run()` mengaktifkan `_O_BINARY` pada `stdin`/`stdout` agar `\r\n` framing JSON-RPC tidak rusak.
- `signatureHelpProvider` telah dihapus dari iklan kapabilitas pada `v3.0.0` sampai implementasinya selesai.
- File `src/lsp_index.c` tidak ada di repositori; seluruh fitur LSP v2 berada di `src/lsp.c` dan `src/lsp_features.c`.

---

## 5. Peta Modul Aktual (`include/` & `src/`)

| Subsistem | Header (`include/`) | Sumber (`src/`) | Tanggung Jawab |
| :--- | :--- | :--- | :--- |
| CLI & Entry | `cli.h`, `version.h` | `main.c`, `cli.c`, `cli_dispatch.c` | Dispatch subcommand, flag, versi `3.0.0`, exit code |
| Diagnostik & Loader | `diag.h`, `file_loader.h` | `diag.c`, `file_loader.c` | Buffer `Diagnostic.file[256]`, cetak error ASCII/JSON, baca file `<= 16 MiB` |
| Frontend Bahasa | `token.h`, `lexer.h`, `ast.h`, `parser.h` | `lexer.c`, `token_util.c`, `ast.c`, `parser.c`, `parser_stmt.c`, `parser_decl.c` | Tokenisasi `line:col`, recursive-descent AST |
| Nilai & Memori | `types.h`, `value.h`, `array.h`, `map.h`, `struct_val.h`, `env.h`, `cast.h`, `arena.h`, `closure.h` | `types.c`, `value.c`, `array.c`, `map.c`, `struct_val.c`, `env.c`, `cast.c`, `arena.c`, `closure.c` | Sistem tipe, scope, array, map, struct, casting, arena, upvalue refcount |
| Tree-Walk Evaluator | `eval.h` | `eval.c`, `eval_ops.c`, `eval_ctrl.c`, `eval_fn.c` | Eksekusi AST, operator, kontrol alur, fungsi/method/import |
| Bytecode & VM | `bytecode.h`, `bc_internal.h`, `vm.h` | `bc_compiler.c`, `bc_compiler_stmt.c`, `bc_serial.c`, `vm.c` | Compiler AST->bytecode, `.zbc` (28B+CRC32+RLE), dispatch VM |
| JSON & `.env` | `json.h`, `dotenv.h` | `json_parse.c`, `json_write.c`, `dotenv.c` | Parser/serializer JSON C11, escaping string, `.env` loader |
| Built-in Stdlib | `builtins.h` | `builtins_io.c`, `builtins_stdin.c`, `builtins_std.c`, `builtins_fs.c`, `builtins_time.c`, `builtins_path.c`, `builtins_match.c`, `builtins_db.c` | 52 built-in non-HTTP (48 default + 4 SQLite opsional) |
| HTTP Server & Client | `http.h`, `http_loop.h` | `builtins_http.c`, `http_parse.c`, `http_router.c`, `http_middleware.c`, `http_server.c`, `http_client.c`, `http_loop_linux.c`, `http_loop_win.c` | HTTP/1.1 non-blocking `epoll`/`WSAPoll`, middleware, CORS, `http_get`/`http_post` |
| Tooling & LSP | `repl.h`, `fmt.h`, `lint.h`, `lsp.h`, `pkg.h` | `repl.c`, `fmt.c`, `lint.c`, `docgen.c`, `lsp.c`, `lsp_features.c`, `pkg_toml.c`, `pkg_cmd.c` | REPL, formatter, linter statis, docgen `///`, LSP v2, package manager lokal |

Total: **31 header**, **55 file `.c`**, **9.858 LOC** (termasuk kedua backend `http_loop_linux.c` dan `http_loop_win.c`).

---

## 6. Trade-off Desain & Daftar Refactor (`> 300 LOC`)

Trade-off sadar pada `v3.0.0`:
- **Tree-walk + Stack VM berdampingan:** memudahkan debugging AST dan verifikasi parity `20/20` dengan mengorbankan duplikasi logika kontrol alur sampai migrasi optimasi `v4.9.0`.
- **Single-threaded event loop non-blocking:** menghindari data race pada `Env` dan `ZMap` di C11 tanpa mutex kompleks; worker konkurensi *share-nothing* dijadwalkan pada `v4.5.0`.
- **Header-only OS switching (`#ifdef _WIN32` + split `http_loop_*.c`):** menjaga build Windows tetap `-static` tanpa runtime tambahan.

8 file sumber yang saat ini melebihi batas panduan `300 LOC` dan dijadwalkan dipecah sebelum/di awal Fase 12 (`v3.1.0`):

| File | LOC Saat Ini | Saran Pemecahan |
| :--- | :--- | :--- |
| `src/parser.c` | `445` | Pisahkan expression precedence ke `src/parser_expr.c` |
| `src/vm.c` | `423` | Pisahkan helper call/try/index ke `src/vm_ops.c` |
| `src/eval.c` | `410` | Pisahkan evaluasi literal/koleksi ke `src/eval_expr.c` |
| `src/bc_compiler_stmt.c` | `354` | Pisahkan compilation `try`/`switch`/`loop` ke `src/bc_compiler_ctrl.c` |
| `src/ast.c` | `351` | Pisahkan `ast_dump` ke `src/ast_dump.c` |
| `src/eval_fn.c` | `325` | Pisahkan resolusi `import` ke `src/eval_import.c` |
| `src/lsp.c` | `318` | Pisahkan `completion`/`hover`/`definition` ke `src/lsp_nav.c` |
| `src/bc_serial.c` | `304` | Pisahkan reader/writer tabel konstanta ke `src/bc_const.c` |
