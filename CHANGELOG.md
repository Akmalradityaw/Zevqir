# Changelog

Seluruh perubahan teknis dicatat berdasarkan status aktual kode dan pengujian di repositori.

## v3.0.0

Rilis stabil runtime v3 yang menutup seluruh status `[Partial]` dari `v2.0.0` (`v1.4.0`, `v1.8.0`, dan `v1.9.0`) serta merampungkan perbaikan hasil audit kode.

- **`v2.1.0` - Middleware HTTP, Header & Cookie:**
  - Hook middleware `.zvk` dua fase (`http_use("before"|"after", fn)`) dengan short-circuit respons di fase `before`.
  - Parsing header lowercase (`req["headers"]`, maks 64 header) dan `Cookie:` (`req["cookies"]`).
  - Helper `http_cors(origin)`, dukungan header respons custom dengan guard CRLF `http_header_is_safe()`, dan penghapusan alokasi ganda `params` di `src/http_server.c`.
- **`v2.2.0` - Event Loop Non-Blocking Lintas OS:**
  - Multiplexing `epoll` di Linux (`src/http_loop_linux.c`) dan `WSAPoll` di Windows (`src/http_loop_win.c`).
  - Idle timeout 5 detik (`ZEVQIR_HTTP_IDLE_MS = 5000`) dan batas koneksi simultan 256 (`ZEVQIR_HTTP_MAX_CONNS = 256`) yang mengembalikan `503`.
- **`v2.3.0` - Bytecode VM Penuh, Closure & Format `.zbc`:**
  - Anonymous `fn` dan lexical closure mutable (`TYPE_FUNC`, upvalue `ZCell`/`ZClosure`).
  - Format disk biner `.zbc` dengan header 28 byte (`"ZVBC"`, versi `1`, offset CRC32 di byte 24..27), tabel file, dan tabel baris RLE `BcLineRun`.
  - Subcommand `zevqir compile <f> -o <out.zbc>` dan eksekusi langsung `zevqir run <file.zbc>`.
  - Parity `20/20` antara tree-walk, `--vm`, dan `.zbc` termasuk `try { return ...; } finally { ... }`, uncaught `throw` + `finally` (perbaikan `src/eval_ctrl.c`), serta pemeriksaan arity pada `OP_CALL_NAME` di `src/vm.c`.
- **`v2.4.0` - Stdlib Produktivitas:**
  - Tambahan built-in `time_now_ms`, `time_sleep_ms`, `date_format`, `os_platform`, `path_join`, `path_dir`, `path_base`, `path_ext`, `fs_mkdir`, `fs_remove`, `fs_list`.
  - Pencocokan pola `str_match` (glob `*`/`?` linear-time) dan `regex_match` (subset regex dengan batas panjang pola `128` dan step budget `100000` untuk mencegah backtracking eksponensial/ReDoS).
- **`v2.5.0` - Linter Statis & Diagnostik JSON:**
  - Aturan lint AST (`LINT_UNUSED_VAR`, `LINT_UNREACHABLE`, suppress prefix `_`), flag `--json` dan `--deny-warnings`.
  - Perbaikan `Diagnostic.file` menjadi array tetap `char file[256]` di `include/diag.h`/`src/diag.c` untuk menghilangkan bug ASan `heap-use-after-free`.
  - Escaping `json_escape_str()` pada output `check --json` di `src/main.c`.
- **`v2.6.0` - Package Manager Lokal:**
  - Pemecahan router subcommand ke `src/cli_dispatch.c`.
  - Manifest `zevqir.toml` dan lockfile `zevqir.lock`, subcommand `init`, `add --path`, `install`, `pkg list`, dan resolusi `import "pkg:<name>"`.
  - Validasi nama paket anti path traversal dan penolakan karakter `"`, `\r`, `\n` pada `--path` (anti injeksi TOML).
- **`v2.7.0` - Ekstensi Zed & VS Code:**
  - Scaffolding crate Rust WASM `extensions/zevqir-zed/{Cargo.toml,src/lib.rs}` dan draf `languages/zevqir/redactions.scm`.
  - Sinkronisasi syntax highlighting, snippet, dan asosiasi `zevqir.toml` di `extensions/zevqir-vscode/`.
- **`v2.8.0` - LSP v2:**
  - Dukungan `documentSymbol`, `formatting`, `rename`, dan `semanticTokens/full` (`keyword`, `string`, `number`).
  - Buffer respons dinamis `LspBuf` berbasis `realloc` di `src/lsp_features.c` (menghapus batas statis 4096 byte).
  - Iklan dan stub `signatureHelpProvider` dihapus saat audit karena belum diimplementasikan penuh; fitur ini ditunda ke rilis berikutnya.
- **`v2.9.0` - HTTP Client, SQLite Opsional & Docgen:**
  - Built-in `http_get`/`http_post` lintas OS (`http://` saja; `https://` ditolak eksplisit hingga `v4.6.0`) dengan guard `http_header_is_safe(url)`, timeout socket `SO_RCVTIMEO`/`SO_SNDTIMEO` 10 detik, dan loop `send_all()`.
  - Adapter SQLite parameterized opsional (`db_open`, `db_exec`, `db_query`, `db_close`) di balik build flag `WITH_SQLITE=1`.
  - Generator dokumentasi Markdown `zevqir doc <file.zvk> [-o <out.md>]` dari komentar `///`.
- **Catatan audit `v3.0.0`:**
  - Refactor pemecahan 8 file `src/*.c` yang melebihi batas `300 LOC` ditunda sebagai langkah terpisah sebelum/di awal Fase 12 (`v3.1.0`).

## v2.0.1

- Portabilitas Windows native (`#ifdef _WIN32`): `_fullpath`/separator path Windows di `src/eval_fn.c`, Winsock2 penuh (`WSAStartup`/`WSACleanup`, `send`/`recv`, `closesocket`, `QueryPerformanceCounter`) di `src/http_server.c`, dan mode binary `stdio` di `src/lsp.c`.
- Target `make windows` standalone (`x86_64-w64-mingw32-gcc -static -lws2_32 -lm`) tanpa ketergantungan DLL MinGW.
- Installer GUI Windows Inno Setup (`installer/zevqir.iss`) dengan `ChangesEnvironment=yes`, pengecekan duplikat `PATH` aman (`REG_EXPAND_SZ`), ikon `.zvk` (`assets/zevqir-icon.ico`), dan menu klik kanan `Run with Zevqir` (`cmd.exe /k`).
- Workflow rilis otomatis `.github/workflows/release.yml` (tarball Linux + `scripts/install.sh`, installer Windows, dan `SHA256SUMS.txt`).

## v2.0.0

- Fase 0-1: diagnostik ASCII (`diag`), file loader `16 MiB`, lexer `line:col` (`//`, `/* */`), `--dump-tokens`, parser recursive-descent, AST, `--dump-ast`.
- Fase 2: sistem tipe (`int`, `float`, `bool`, `char`, `string`, `null`, `void`), `let`/`const`, lexical scope, casting `as`, operator aritmatika (`int64_t`), relasi, logika short-circuit, unary, compound assignment.
- Fase 3: `print`/`println`, input interaktif `stdin` (`readLine`, `readInt`, `readFloat`, `readBool`), mode REPL (`.help`, `.vars`, `.type`, `.clear`, `.exit`) dengan blok multi-baris `{}`.
- Fase 4: blok leksikal `{}`, `if`/`else if`/`else`, ternary `?:`, `switch`/`case`/`default` dengan aturan `break` ketat & deteksi duplicate case, loop `for`/`while`/`do-while`, `break`, `continue`, `--max-steps`.
- Fase 5: fungsi `fn`, rekursi, stack trace (`ZEVQIR_MAX_CALL_DEPTH = 256`), `array` (`push`, `pop`, `len`, bounds check), `map` (`has`, `keys`, `remove`), built-in `str_*`/`math_*`/`to_*`, `try`/`catch`/`finally`/`throw`.
- Fase 6-7: module `import` dengan cache & deteksi circular import, file I/O (`fs_read`/`fs_write`/`fs_append`/`fs_exists`), `struct` & method `self`, JSON parser/serializer C11, arena allocator, `docs/LANGUAGE_SPEC.md`, `README.md`.
- Fase 8: server HTTP/1.1 POSIX dengan `Content-Length` penuh, handler fungsi `.zvk`, path param `:id`, query string URL-decode, `405` + `Allow`, `/_debug` ber-flag `--debug`, auto-parse JSON body, graceful shutdown `SIGINT`/`SIGTERM`.
- Fase 9: `.env` loader (`env_load`, `env_get`), `zevqir check`/`test`/`fmt`, bytecode VM subset (`--vm`), `docs/SECURITY.md`, suite E2E 12 skenario (`make e2e`).

## v0.1.1

- Parser argumen CLI (`--version`, `-v`, `--help`, `-h`, `run`, `repl`) dan exit code standar.

## v0.1.0

- Struktur direktori C11 (`include/`, `src/`, `tests/`), `Makefile` ketat (`-Werror -pedantic`), `version.h`.
