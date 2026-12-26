# Changelog

## v3.0.0
- Menutup seluruh status `[Partial]` dari `v2.0.0`:
  - `v2.1.0`: middleware HTTP `.zvk` (`http_use("before"|"after", fn)`), `req["headers"]`, `req["cookies"]`, header respons + CRLF guard, `http_cors()`.
  - `v2.2.0`: event loop non-blocking lintas OS (`epoll` Linux + `WSAPoll` Windows), idle timeout 5s, batas koneksi (`503`).
  - `v2.3.0`: anonymous `fn` & lexical closure mutable (upvalue `ZCell`), bytecode VM penuh, format disk `.zbc` (header 24B + CRC32 + file table + RLE `lines[]`), `zevqir compile`, parity `18/18`.
- `v2.4.0`: stdlib produktivitas (`time_now_ms`, `time_sleep_ms`, `date_format`, `path_join`/`dir`/`base`/`ext`, `os_platform`, `fs_mkdir`/`remove`/`list`, `str_match` glob + `regex_match`).
- `v2.5.0`: linter statis (`LINT_UNUSED_VAR`, `LINT_UNREACHABLE`, suppress prefix `_`), `--json`, `--deny-warnings`.
- `v2.6.0`: pemecahan `src/cli_dispatch.c` + package manager lokal (`zevqir.toml`, `zevqir.lock`, `init`/`add`/`install`/`pkg list`, `import "pkg:<name>"`, validasi nama anti path traversal).
- `v2.7.0`: adapter WASM Zed LSP (`extensions/zevqir-zed/{Cargo.toml,src/lib.rs}`), `redactions.scm`, sinkronisasi syntax VS Code & `zevqir.toml`.
- `v2.8.0`: LSP v2 (`documentSymbol`, `formatting`, `rename`, `signatureHelp`, `semanticTokens/full`) + suite `tests/test_lsp.py`.
- `v2.9.0`: HTTP client (`http_get`/`http_post`, reject `https://` sampai TLS `v4.6.0`), wrapper SQLite parameterized opsional (`WITH_SQLITE=1`), dan generator dokumentasi `zevqir doc`.

## v2.0.1
- Portabilitas Windows native (`#ifdef _WIN32`): `_fullpath`/pemisah path Windows di `src/eval_fn.c`, Winsock2 penuh (`WSAStartup`/`WSACleanup`, `send`/`recv`, `closesocket`, `QueryPerformanceCounter`) di `src/http_server.c`, dan mode binary stdio di `src/lsp.c`.
- Target `make windows` standalone (`x86_64-w64-mingw32-gcc -static -lws2_32 -lm`) tanpa ketergantungan DLL MinGW.
- Installer GUI Windows Inno Setup (`installer/zevqir.iss`) dengan `ChangesEnvironment=yes`, cek duplikat `PATH` aman (`REG_EXPAND_SZ`), ikon `.zvk` (`assets/zevqir-icon.ico`), dan klik kanan `Run with Zevqir` (`cmd.exe /k`) tanpa membajak asosiasi klik 2x editor.
- Workflow rilis otomatis `.github/workflows/release.yml` (tarball Linux + `scripts/install.sh`, installer Windows, dan `SHA256SUMS.txt`).

## v2.0.0
- Fase 0-1: diagnostik ASCII (`diag`), file loader 16 MiB, lexer `line:col` (`//`, `/* */`), `--dump-tokens`, parser recursive-descent, AST, `--dump-ast`.
- Fase 2: sistem tipe (`int`, `float`, `bool`, `char`, `string`, `null`, `void`), `let`/`const`, lexical scope, casting `as`, operator aritmatika (overflow-safe `int64_t`), relasi, logika short-circuit, unary, compound assignment.
- Fase 3: `print`/`println`, input interaktif `stdin` (`readLine`, `readInt`, `readFloat`, `readBool`), mode REPL (`.help`, `.vars`, `.type`, `.clear`, `.exit`) dengan blok multi-baris `{}`.
- Fase 4: blok leksikal `{}`, `if`/`else if`/`else`, ternary `?:`, `switch`/`case`/`default` dengan aturan `break` ketat & deteksi duplicate case, loop `for`/`while`/`do-while`, `break`, `continue`, `--max-steps`.
- Fase 5: fungsi `fn`, rekursi, stack trace (`MAX_CALL_DEPTH = 256`), `array` (`push`, `pop`, `len`, bounds check), `map` (`has`, `keys`, `remove`), built-in `str_*`/`math_*`/`to_*`, `try`/`catch`/`finally`/`throw`.
- Fase 6-7: module `import` dengan cache & deteksi circular import, file I/O (`fs_read`/`fs_write`/`fs_append`/`fs_exists`), `struct` & method `self`, JSON parser/serializer C11, arena allocator, `docs/LANGUAGE_SPEC.md`, `README.md`.
- Fase 8: server HTTP/1.1 POSIX dengan pembacaan `Content-Length` penuh, handler fungsi `.zvk`, path param `:id`, query string URL-decode, `405` + `Allow`, `/_debug` ber-flag `--debug`, auto-parse JSON body, graceful shutdown `SIGINT`/`SIGTERM`.
- Fase 9: `.env` loader (`env_load`, `env_get`), `zevqir check`/`test`/`fmt`, bytecode VM subset (`--vm`), `docs/SECURITY.md`, suite E2E 12 skenario (`make e2e`).

## v0.1.1
- Parser argumen CLI (`--version`, `-v`, `--help`, `-h`, `run`, `repl`) dan exit code standar.

## v0.1.0
- Struktur direktori C11 (`include/`, `src/`, `tests/`), `Makefile` ketat (`-Werror -pedantic`), `version.h`.
