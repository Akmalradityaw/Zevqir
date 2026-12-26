# Changelog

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
