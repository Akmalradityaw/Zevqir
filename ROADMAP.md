# Roadmap Pengembangan Zevqir (`v0.1.0` sampai `v2.0.0`)

**Zevqir** (ekstensi resmi `.zvk`) adalah bahasa pemrograman yang dibangun dari nol dengan **C11** di WSL2 Debian 13 (monorepo `~/my-lang`), tanpa dependensi pihak ketiga untuk runtime inti.

Arah utama roadmap ini: pengguna harus bisa menulis file `.zvk`, menjalankannya dari terminal (`zevqir run <file.zvk>`), menerima input interaktif dari `stdin`, memakai tipe data, `if`/`else`, `switch`, dan perulangan, serta bekerja di REPL **jauh sebelum** menyentuh socket TCP atau HTTP API.

---

## Alur Progresi Arsitektur

```text
[Fase 0: v0.1.x]  CLI, Build System (C11 ketat), version.h, Diagnostik ASCII
        |
        v
[Fase 1: v0.2.x]  Lexer (line, col), Parser Recursive-Descent, AST, --dump-*
        |
        v
[Fase 2: v0.3.x]  Tipe Data, Variabel/Konstanta, Scope, Operator, Evaluator
        |
        v
[Fase 3: v0.4.x]  print/println, Input Interaktif (stdin), REPL + Perintah Sesi
        |
        v
[Fase 4: v0.5.x]  if/else, ternary, switch/case/default, for/while/do-while
        |
        v
[Fase 5: v0.6-0.7] Fungsi, Rekursi, Stack Trace, Array/Map, Stdlib, try/catch
        |
        v
[Fase 6: v0.8-0.9] Module Import, File I/O, Struct, JSON C11, Audit Memori
        |
        v
[Fase 7: v1.0.0]  Rilis Stabil Bahasa Inti Terminal (EBNF Terkunci, E2E)
        |
        v
[Fase 8: v1.1-1.5] TCP/HTTP Server, Route Handler .zvk, Middleware, /_debug
        |
        v
[Fase 9: v1.6-2.0] .env, Test Runner, Worker Pool, Bytecode VM, Rilis v2.0.0
```

---

## Konvensi Sintaks Dasar `[Proposed]`

Hasil audit repo menunjukkan bahwa sintaks `.zvk` yang sudah ada di `examples/api.zvk` hanya mencakup `serve <port>` dan `route <METHOD> "<path>" { return { ... } }`, sementara `compiler/lexer.c` saat ini memakai komentar `#`. Karena dokumen `PRD.md` dan `ARCHITECTURE.md` belum tersedia di repo, konvensi berikut ditetapkan sebagai standar usulan untuk seluruh Fase 0 sampai Fase 9:

- Ekstensi file: `.zvk`.
- Komentar: `// baris` dan `/* blok */` (komentar `#` dari prototype lama tidak dipertahankan di grammar baru agar seragam dengan gaya C/Java).
- Akhir statement: `;` wajib untuk statement tunggal (mirip Java) agar batas ekspresi di file dan REPL tidak ambigu.
- Deklarasi variabel dan konstanta: `let <nama>: <tipe> = <ekspresi>;` dan `const <nama>: <tipe> = <ekspresi>;`. Inferensi tipe diizinkan hanya bila inisialisasi eksplisit ada (`let x = 10;` menjadi `int`).
- Tipe primitif: `int` (64-bit signed `int64_t`), `float` (64-bit IEEE-754 `double`), `bool`, `char`, `string`, `null`, `void` (khusus return fungsi).
- Pengetikan: **static typing saat runtime-check/type-check awal** (setiap variabel terikat tipe saat deklarasi; assignment dengan tipe berbeda gagal sebagai type error, konversi dilakukan eksplisit dengan `as` atau fungsi konversi).
- Output terminal: `print(expr)` (tanpa newline) dan `println(expr)` (dengan newline).
- Input terminal (alur setara `Scanner` di Java): `readLine()`, `readInt()`, `readFloat()`, `readBool()`.
- Koleksi: `array<T>` (contoh literal `[1, 2, 3]`) dan `map<string, T>` (contoh literal `{"a": 1}`).
- Fungsi: `fn <nama>(<param>: <tipe>, ...) -> <tipe_return> { ... }`.
- Struct: `struct <Nama> { <field>: <tipe>; ... }`.
- Error handling: `try { ... } catch (e) { ... } finally { ... }` dan `throw <ekspresi>;`.
- Blok HTTP (baru masuk di Fase 8): handler route adalah fungsi atau blok `.zvk` penuh yang menerima `req` dan mengembalikan respons JSON/status.

---

## Tabel Master Roadmap (`v0.1.0` sampai `v2.0.0`)

| Versi | Fase | Tema | Fitur Inti | Estimasi File | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `v0.1.0` | Fase 0 | Struktur C11 & Build | Tata letak `src/`/`include/`/`tests/`, `Makefile` ketat, `version.h` | 6 | `[Done]` |
| `v0.1.1` | Fase 0 | CLI & Exit Code | Flag `--version`, `-v`, `--help`, parser argumen, exit code standar | 5 | `[Done]` |
| `v0.1.2` | Fase 0 | Loader & Diagnostik | Pembaca file `.zvk` aman, struct error ASCII (`line`, `col`) | 5 | `[Done]` |
| `v0.2.0` | Fase 1 | Lexer & Literals | Token zero-copy (`line`, `col`), komentar `//`/`/* */`, literals | 5 | `[Done]` |
| `v0.2.1` | Fase 1 | Dump Tokens | Mode `--dump-tokens`, pelaporan error leksikal dengan potongan baris | 4 | `[Done]` |
| `v0.2.2` | Fase 1 | Parser & AST Dasar | Recursive-descent awal, node AST, mode `--dump-ast` | 6 | `[Done]` |
| `v0.3.0` | Fase 2 | Sistem Tipe & Nilai | Tipe `int`, `float`, `bool`, `char`, `string`, `null`, escape sequence | 6 | `[Done]` |
| `v0.3.1` | Fase 2 | Variabel & Scope | `let`, `const`, type check, environment scope, casting `as` | 6 | `[Done]` |
| `v0.3.2` | Fase 2 | Operator & Evaluator | Aritmatika, relasi, logika, unary, `+=`/`-=`, presedens ekspresi | 6 | `[Done]` |
| `v0.4.0` | Fase 3 | Output Terminal | `zevqir run <file.zvk>`, `print`, `println`, output terformat | 5 | `[Done]` |
| `v0.4.1` | Fase 3 | Input Interaktif | `readLine`, `readInt`, `readFloat`, `readBool` dengan validasi `stdin` | 5 | `[Done]` |
| `v0.4.2` | Fase 3 | REPL Interaktif | `zevqir` / `zevqir repl`, multi-baris `{}`, `.help`/`.vars`/`.type`/`.clear`/`.exit` | 6 | `[Done]` |
| `v0.5.0` | Fase 4 | Percabangan | Lexical block `{}`, `if`/`else if`/`else`, ekspresi ternary `?:` | 5 | `[Done]` |
| `v0.5.1` | Fase 4 | Switch Statement | `switch`/`case`/`default`, aturan `break`, larangan fallthrough implisit | 5 | `[Done]` |
| `v0.5.2` | Fase 4 | Perulangan | `for`, `while`, `do-while`, `break`, `continue`, iteration/stack guard | 6 | `[Done]` |
| `v0.6.0` | Fase 5 | Fungsi & Rekursi | `fn`, parameter, `return`, rekursi, stack trace saat error | 6 | `[Done]` |
| `v0.6.1` | Fase 5 | Koleksi Array | `array<T>`, literal `[...]`, indexing, bounds check, `len`/`push`/`pop` | 5 | `[Done]` |
| `v0.6.2` | Fase 5 | Koleksi Map | `map<string, T>`, literal `{...}`, akses key, `keys`/`has`/`remove` | 5 | `[Done]` |
| `v0.7.0` | Fase 5 | Stdlib Awal | Built-in string, math (`abs`, `sqrt`, `pow`, `floor`, `ceil`), konversi tipe | 5 | `[Done]` |
| `v0.7.1` | Fase 5 | Error Terstruktur | `try`/`catch`/`finally`/`throw`, kategori error (`SYNTAX`/`TYPE`/`RUNTIME`/`IO`) | 6 | `[Done]` |
| `v0.8.0` | Fase 6 | Module Import | `import "<path>"`, resolusi path relatif, deteksi circular import | 6 | `[Done]` |
| `v0.8.1` | Fase 6 | File I/O Lokal | `fs_read`, `fs_write`, `fs_exists`, `fs_append` dengan batas path/size | 5 | `[Done]` |
| `v0.8.2` | Fase 6 | Struct & Method | `struct`, inisialisasi field, akses `.`, method dengan `self` | 6 | `[Done]` |
| `v0.9.0` | Fase 6 | JSON Engine C11 | `json_parse` dan `json_stringify` murni C11 dengan escape penuh | 6 | `[Done]` |
| `v0.9.1` | Fase 6 | Audit Memori | Arena/ownership cleanup, uji ASan/UBSan + Valgrind nol leak | 6 | `[Done]` |
| `v1.0.0` | Fase 7 | Rilis Inti Stabil | Grammar EBNF terkunci, regresi E2E, benchmark WSL2, referensi bahasa | 7 | `[Done]` |
| `v1.1.0` | Fase 8 | Socket & HTTP Parser | TCP socket POSIX, HTTP/1.1 parser dengan `Content-Length` penuh | 6 | `[Done]` |
| `v1.2.0` | Fase 8 | Route Handler `.zvk` | Router `GET`/`POST`/`PUT`/`DELETE` memanggil fungsi/blok `.zvk` | 6 | `[Done]` |
| `v1.3.0` | Fase 8 | Param, Query & Status | Path param `:id`, query parser, status `200`/`400`/`404`/`405`/`500`, `Allow` | 6 | `[Done]` |
| `v1.4.0` | Fase 8 | Middleware & Debug | Middleware `before`/`after`, log request ASCII, endpoint `/_debug` | 6 | `[Partial]` |
| `v1.5.0` | Fase 8 | JSON API & Shutdown | Body JSON terintegrasi, `json_escape`, `SIGINT`/`SIGTERM` graceful shutdown | 6 | `[Done]` |
| `v1.6.0` | Fase 9 | Config & `.env` | Parser `.env`, `env_get`, mode dev/prod | 5 | `[Done]` |
| `v1.7.0` | Fase 9 | Test Runner & Tooling | `zevqir test`, `zevqir check`, `zevqir fmt` dasar | 6 | `[Done]` |
| `v1.8.0` | Fase 9 | Worker & `poll`/`epoll` | Non-blocking I/O loop dan worker pool terbatas Linux | 6 | `[Partial]` |
| `v1.9.0` | Fase 9 | Bytecode VM (`.zbc`) | Evaluasi & compiler tree-walk ke bytecode VM stack-based | 7 | `[Partial]` |
| `v2.0.0` | Fase 9 | Hardening & Rilis v2 | Audit keamanan HTTP/parser, soak test, rilis stabil bahasa + backend | 7 | `[Done]` |


> Catatan status implementasi `v2.0.0`: hampir seluruh fitur inti (`v0.1.0` sampai `v2.0.0`) sudah diimplementasikan dan lolos `make test`, `make e2e` (12 suite), ASan/UBSan, dan Valgrind 0 leak. Tiga versi ditandai `[Partial]` karena memakai implementasi ringkas: `v1.4.0` (logging ASCII & `/_debug` ber-flag `--debug` aktif, hook middleware `.zvk` belum terhubung), `v1.8.0` (loop HTTP masih blocking `accept()`, belum `epoll()`), dan `v1.9.0` (`--vm` baru mencakup subset ekspresi + `print`/`println`, belum serialisasi `.zbc` ke disk).

Catatan status kode saat ini: prototype HTTP `v0.6.4` di repo (`main.c`, `compiler/`, `runtime/http.*`, `vm/`, `examples/api.zvk`) berstatus **`[Legacy-HTTP]`**. Lihat bagian **Strategi Rekonsiliasi Prototype HTTP `v0.6.x`** di bawah.

---

## Aturan Eksekusi untuk AI Agent (Browser & CLI)

Aturan ini wajib dipatuhi setiap kali satu versi dari `ROADMAP.md` disalin ke AI agent (di browser maupun CLI):

1. **Dilarang menulis kode setengah-setengah:** dilarang memakai `// ...`, `// kode lainnya sama`, `// TODO: implementasikan nanti`, stub fungsi kosong, atau pseudocode sebagai pengganti kode C11 asli.
2. **File utuh dari awal sampai akhir:** setiap file `.h` dan `.c` yang dibuat atau diubah wajib ditulis lengkap dari include guard / `#include` pertama hingga baris penutup terakhir, termasuk perubahan `Makefile`, `version.h`, dan file test.
3. **Aturan batching/chunking saat melebihi batas output:** jika satu versi menghasilkan terlalu banyak kode untuk satu balasan agent browser, agent wajib membagi pengiriman per kelompok file bernomor (`Bagian 1/N: include/...`, `Bagian 2/N: src/...`, dan seterusnya) dan berhenti tepat di batas file utuh sambil menyebutkan daftar file yang akan dikirim pada giliran berikutnya. Dilarang meringkas kode demi memaksakan muat dalam satu pesan.
4. **Batas modular 300 baris per file sumber (LOC):** setiap file kode sumber (`.c` atau `.h`) wajib dirancang `<= 300` baris. Jika sebuah modul berpotensi melebihi 300 baris, pecah secara eksplisit menjadi beberapa file dengan tanggung jawab tunggal sesuai manifest file versi tersebut.
5. **Standar teknis & keamanan memori:** target kompilasi wajib `clang -std=c11 -Wall -Wextra -Werror -pedantic` di WSL2 Debian 13, verifikasi sanitasi dengan `-fsanitize=address,undefined` dan `valgrind --leak-check=full`. Semua output CLI, REPL, diagnostik, dan log wajib ASCII murni tanpa emoji (gunakan `[OK]`, `[ERR]`, `[WARN]`, `->`, `|`).
6. **Berbasis konteks tanpa regresi:** setiap versi hanya mengubah file yang tercantum di manifest file-nya dan tidak boleh memutus fitur atau test dari versi sebelumnya.

---

## Strategi Rekonsiliasi Prototype HTTP `v0.6.x`

Hasil audit langsung repo `~/my-lang` saat ini:
- Repo **belum menjadi repositori Git** (`fatal: not a git repository`).
- File yang ada: `Makefile`, `version.h` (`0.6.4`), `main.c`, `compiler/lexer.{c,h}`, `compiler/parser.{c,h}`, `runtime/http.{c,h}`, `vm/vm.{c,h}` (stale, tidak masuk `Makefile`), `examples/api.zvk`, `tests/test_parser.c`, `.zed/tasks.json`, serta folder bukti uji `test-screenshots/v0.6.{2,3,4}/`.
- Tidak ada file `README.md`, `PRD.md`, `ARCHITECTURE.md`, `RULES.md`, `PHASES.md`, `MEMORY.md`, atau `CHANGELOG.md`.
- Masalah nyata yang ditemukan di prototype lama:
  - `Makefile` belum memakai `-Werror -pedantic`.
  - `main.c` tidak memanggil `program_free(&prog)` setelah `start_http_server()` kembali (leak saat keluar jalur normal/gagal bind).
  - `compiler/lexer.h` tidak melacak `column`, dan `lexer.c` memakai komentar `#` (berbeda dengan `ROADMAP.md` lama yang menyebut `//`).
  - `compiler/parser.c` menyalin mentah isi `{ ... }` tanpa validasi JSON; `return "string"` dikirim sebagai `application/json` tanpa tanda kutip JSON.
  - `runtime/http.c` hanya melakukan 1 kali `read()` ke `buf[4096]` dan mengabaikan `Content-Length`.
  - `vm/vm.c` memanggil `start_http_server(app->port)` dengan 1 argumen, padahal `runtime/http.h` membutuhkan 3 argumen.

### Opsi Aman Sebelum Memulai `v0.1.0`

1. Inisialisasi Git di `~/my-lang` terlebih dahulu (`git init`), commit kondisi saat ini, lalu buat branch dan tag arsip:
   ```bash
   git init
   git add -A
   git commit -m "chore: snapshot legacy HTTP prototype v0.6.4"
   git tag legacy/http-v0.6.4
   git branch legacy-http-v0.6.4
   ```
2. Pindahkan kode lama ke folder sementara `legacy/http-v0.6.4/` (atau biarkan hanya di branch `legacy-http-v0.6.4`) saat memulai branch `main` untuk fondasi bahasa inti `v0.1.0`. Kode `legacy/http-v0.6.4` tidak dihapus dan tetap bisa dijadikan referensi langsung saat memasuki Fase 8 (`v1.1.0` sampai `v1.5.0`).
3. Arsip `test-screenshots/v0.6.{2,3,4}/` tetap disimpan pada tag `legacy/http-v0.6.4` sebagai bukti pengujian prototype awal.

### Tabel Pemetaan Fitur Prototype `v0.6.4` ke Roadmap Baru

| Fitur / File Lama (`v0.6.4`) | Lokasi Saat Ini | Masalah / Catatan | Target Versi Baru |
| :--- | :--- | :--- | :--- |
| Flag CLI `--version`, `-v` | `main.c` (`L46-L49`) | Dipertahankan langsung di awal bahasa inti | `v0.1.1` |
| `version.h` terpusat | `version.h` | Dipertahankan sebagai `include/version.h` | `v0.1.0` |
| Pembaca file `.zvk` | `main.c` (`read_file`) | Dipisah ke modul `src/file_loader.c` dengan batas ukuran | `v0.1.2` |
| Lexer zero-copy | `compiler/lexer.{c,h}` | Perlu `column`, komentar `//`/`/* */`, dan token ekspresi | `v0.2.0` |
| Parser `serve` / `route` | `compiler/parser.{c,h}` | Diganti parser bahasa umum dulu; `route` masuk ulang di Fase 8 | `v0.2.2` (inti), `v1.2.0` (route) |
| Test parser manual | `tests/test_parser.c` | Diberi target `make test` dan assertion otomatis | `v0.2.2` |
| Prototipe VM stale | `vm/vm.{c,h}` | Signature `start_http_server` rusak; dirancang ulang setelah tree-walk stabil | `v1.9.0` |
| Socket TCP & HTTP parser | `runtime/http.c` | Perlu loop baca berbasis `Content-Length`, bukan 1x `read(4096)` | `v1.1.0` |
| Routing & method HTTP | `runtime/http.c` | Dipindah agar handler berupa fungsi/blok `.zvk`, bukan JSON statis | `v1.2.0` |
| Status `400`, `404`, `405` + `Allow` | `runtime/http.c` | Dipertahankan dan dilengkapi `500` serta parameter path/query | `v1.3.0` |
| Request logging ASCII | `runtime/http.c` | Diseragamkan format `[OK]`/`[ERR]`/status tanpa prefix campur | `v1.4.0` |
| Endpoint `/_debug` | `runtime/http.c` | Dipertahankan di belakang flag mode debug (`--debug` / `.env`) | `v1.4.0` |
| `json_escape` & body JSON | `runtime/http.c` | Digantikan oleh JSON engine penuh C11 dari Fase 6 | `v0.9.0` (engine), `v1.5.0` (HTTP) |

---

## Fase 0: Fondasi CLI, Build System & Diagnostik (`v0.1.x`)

### `v0.1.0`: Struktur Modular C11, `Makefile` Ketat & `version.h`

1. **Identitas Versi:** `v0.1.0` | Fase 0 | `[Done]` | Dependensi: tidak ada (snapshot arsip `legacy/http-v0.6.4` disarankan lebih dulu).
2. **Tujuan & Batas Scope:**
   - Tujuan: menyiapkan layout monorepo C11 yang terstruktur (`include/`, `src/`, `tests/`, `examples/`) dengan aturan kompilasi ketat bebas warning.
   - In Scope: `Makefile` (`all`, `debug`, `test`, `valgrind`, `clean`), `include/version.h`, entrypoint minimal `src/main.c`, smoke test `tests/test_smoke.c`, pembaruan `.zed/tasks.json`.
   - Out of Scope: lexer, parser, tipe data, REPL, HTTP socket, networking.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Baru | Konstanta `ZEVQIR_NAME`, `ZEVQIR_VERSION`, `ZEVQIR_EXT` | 20 |
   | `src/main.c` | Baru | Entrypoint minimal mencetak banner `Zevqir v0.1.0` | 30 |
   | `tests/test_smoke.c` | Baru | Memverifikasi konstanta `version.h` tidak kosong | 30 |
   | `Makefile` | Ubah | Build `build/zevqir`, mode `debug` (ASan/UBSan), target `test` dan `valgrind` | 45 |
   | `.zed/tasks.json` | Ubah | Task build, test, dan clean yang cocok dengan `Makefile` baru | 25 |

4. **Spesifikasi Teknis Mendalam:**
   - Grammar/EBNF: belum ada.
   - Konstanta: `#define ZEVQIR_NAME "Zevqir"`, `#define ZEVQIR_VERSION "0.1.0"`, `#define ZEVQIR_EXT ".zvk"`.
   - Flag compiler wajib: `-std=c11 -Wall -Wextra -Werror -pedantic -Iinclude`.
   - Kepemilikan memori: belum ada alokasi heap dinamis di versi ini.
   - Edge case wajib: `make clean` diikuti `make` pada direktori kosong tanpa `build/` harus sukses; `main(int argc, char **argv)` tidak boleh memicu `-Wunused-parameter`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `include/version.h` utuh, `src/main.c` utuh, `tests/test_smoke.c` utuh, `Makefile` utuh, `.zed/tasks.json` utuh (1 batch).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - Belum menjalankan `.zvk`.
   ```text
   $ ./build/zevqir
   Zevqir v0.1.0 (bootstrap ready)
   (exit code: 0)
   ```
   - Kasus error (target tidak ada di `make`):
   ```text
   $ make unknown_target
   make: *** No rule to make target 'unknown_target'.  Stop.
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && ./build/zevqir
   valgrind --leak-check=full --error-exitcode=1 ./build/zevqir
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `make clean && make` lolos tanpa warning dengan `-Werror -pedantic`.
   - [ ] `make test` lolos (`test_smoke`).
   - [ ] `valgrind` melaporkan 0 byte leaked.
   - [ ] Tidak ada emoji di output terminal.
   - Commit: `chore(build): setup C11 layout, strict Makefile, and version.h` | Tag: `v0.1.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.1.0` sesuai manifest file di `ROADMAP.md`. Tulis utuh `include/version.h`, `src/main.c`, `tests/test_smoke.c`, `Makefile`, dan `.zed/tasks.json` tanpa stub atau `// TODO`. Compiler: `clang -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude`. Output CLI ASCII murni tanpa emoji.

---

### `v0.1.1`: Flag CLI Dasar (`--version`, `-v`, `--help`) & Exit Code Standar

1. **Identitas Versi:** `v0.1.1` | Fase 0 | `[Done]` | Dependensi: `v0.1.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menyediakan parsing argumen CLI terpusat dan exit code standar agar seluruh fase berikutnya memakai kontrak perintah yang sama.
   - In Scope: `include/cli.h`, `src/cli.c`, enum `ZevqirExitCode`, perintah `--version`, `-v`, `--help`, `-h`, stub terstruktur subcommand `run`/`repl` yang mengembalikan pesan belum tersedia bila dipanggil sebelum Fase 3.
   - Out of Scope: membaca file `.zvk`, lexer, parser, REPL nyata.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.1.1` | 20 |
   | `include/cli.h` | Baru | Enum `CliCommand`, `ZevqirExitCode`, struct `CliOptions` | 55 |
   | `src/cli.c` | Baru | Parsing `argv` dan fungsi cetak `cli_print_help`/`cli_print_version` | 120 |
   | `src/main.c` | Ubah | Dispatch hasil `cli_parse_args()` dan kembalikan exit code | 50 |
   | `tests/test_cli.c` | Baru | Uji flag valid, argumen kurang, flag tak dikenal | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - Enum exit code: `EXIT_OK = 0`, `EXIT_USAGE = 2`, `EXIT_IO = 3`, `EXIT_SYNTAX = 4`, `EXIT_TYPE = 5`, `EXIT_RUNTIME = 6`.
   - Struct: `typedef struct { CliCommand cmd; const char *input_path; int dump_tokens; int dump_ast; char error[128]; } CliOptions;`.
   - Signature publik: `int cli_parse_args(int argc, char **argv, CliOptions *out);`, `void cli_print_help(FILE *stream, const char *prog);`, `void cli_print_version(FILE *stream);`.
   - Kepemilikan memori: `CliOptions.input_path` meminjam pointer `argv[i]`, tanpa `malloc`.
   - Edge case wajib: `argv[0]` NULL-safe fallback `"zevqir"`; flag tak dikenal (`--bogus`) mengembalikan `EXIT_USAGE` ke `stderr`; `zevqir run` tanpa path file mengembalikan `EXIT_USAGE`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `include/version.h`, `include/cli.h`, `src/cli.c`, `src/main.c`, `tests/test_cli.c`, dan update `SRC` di `Makefile` (1 batch).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --version
   Zevqir v0.1.1
   (exit code: 0)

   $ ./build/zevqir --bogus
   [ERR] Unknown option: --bogus
   Usage: ./build/zevqir <command> [options]
   (exit code: 2)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   ./build/zevqir --version && ./build/zevqir -v && ./build/zevqir --help
   make debug && ./build/test_cli
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `--version`, `-v`, `--help`, `-h` semua mengembalikan exit code `0`.
   - [ ] Flag tak dikenal dan `run` tanpa argumen mengembalikan exit code `2` ke `stderr`.
   - [ ] Semua file `<= 300 LOC`, nol warning `-Werror -pedantic`.
   - Commit: `feat(cli): add argument parser, help/version flags, and exit codes` | Tag: `v0.1.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.1.1` sesuai manifest file di `ROADMAP.md`. Lampirkan kode utuh `include/cli.h`, `src/cli.c`, `src/main.c`, `include/version.h`, `tests/test_cli.c`, dan `Makefile`. Dilarang meringkas atau memakai `// TODO`.

---

### `v0.1.2`: Pembaca File `.zvk` Aman & Diagnostik Error ASCII Murni

1. **Identitas Versi:** `v0.1.2` | Fase 0 | `[Done]` | Dependensi: `v0.1.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memisahkan pembacaan file sumber `.zvk` ke modul sendiri dan menetapkan format pesan error ASCII murni (`file:line:col [CODE] pesan`) beserta cuplikan baris.
   - In Scope: `include/file_loader.h`, `src/file_loader.c`, `include/diag.h`, `src/diag.c`, validasi ekstensi `.zvk` dan batas ukuran file (16 MiB).
   - Out of Scope: tokenisasi, parsing AST, eksekusi kode.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.1.2` | 20 |
   | `include/file_loader.h` | Baru | Struct `SourceBuffer` dan deklarasi `file_load`/`file_free` | 35 |
   | `src/file_loader.c` | Baru | Membaca file ke buffer NUL-terminated dengan cek overflow/batas 16 MiB | 110 |
   | `include/diag.h` | Baru | Enum `DiagKind` (`IO`, `SYNTAX`, `TYPE`, `RUNTIME`) dan struct `Diagnostic` | 45 |
   | `src/diag.c` | Baru | Formatter error ASCII dengan potongan baris dan penanda caret `^` | 120 |
   | `tests/test_diag.c` | Baru | Uji load file valid, file tidak ada, ekstensi salah, cetak caret ASCII | 110 |

4. **Spesifikasi Teknis Mendalam:**
   - `typedef struct { char *data; size_t length; char *path; } SourceBuffer;`.
   - `int file_load(const char *path, SourceBuffer *out, Diagnostic *err);` dan `void file_free(SourceBuffer *buf);`.
   - `void diag_print(FILE *stream, const Diagnostic *d, const char *source);`.
   - Kepemilikan memori: `file_load` mengalokasikan `data` dan `path`; caller wajib memanggil `file_free`. Jika `file_load` gagal, semua buffer internal sudah dibebaskan.
   - Edge case wajib: file kosong (0 byte) tetap valid (`data = "\0"`, `length = 0`); file > 16 MiB ditolak dengan `DIAG_IO`; direktori yang diteruskan sebagai path ditolak (`fopen` atau cek ukuran).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 6 file manifest ditambah pembaruan `Makefile` (`SRC` dan target `test_diag`).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir run examples/tidak_ada.zvk
   [ERR] examples/tidak_ada.zvk: [IO] cannot open file: No such file or directory
   (exit code: 3)

   $ ./build/zevqir run examples/salah.txt
   [ERR] examples/salah.txt: [IO] expected file extension '.zvk'
   (exit code: 3)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_diag
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] File valid 0 byte dan multi-baris terbaca utuh tanpa leak.
   - [ ] Ekstensi non-`.zvk`, file tidak ada, dan file > 16 MiB ditolak dengan `EXIT_IO` (`3`).
   - [ ] Caret `^` muncul tepat di kolom target pada `diag_print`.
   - Commit: `feat(diag): add safe .zvk file loader and ASCII diagnostic formatter` | Tag: `v0.1.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.1.2` sesuai manifest file di `ROADMAP.md`. Tulis utuh `include/file_loader.h`, `src/file_loader.c`, `include/diag.h`, `src/diag.c`, `include/version.h`, `tests/test_diag.c`, dan pembaruan `Makefile`. Pastikan `valgrind` nol leak.

---

## Fase 1: Lexer, Tokenisasi, Parser Dasar & Literals (`v0.2.x`)

### `v0.2.0`: Lexer Zero-Copy (`line`, `column`), Komentar & Literals

1. **Identitas Versi:** `v0.2.0` | Fase 1 | `[Done]` | Dependensi: `v0.1.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: membangun tokenizer zero-copy yang melacak baris dan kolom secara presisi, mendukung komentar `//` dan `/* ... */`, serta literal angka, string, char, boolean, dan null.
   - In Scope: `include/token.h`, `include/lexer.h`, `src/lexer.c`, keyword inti bahasa (`let`, `const`, `fn`, `return`, `if`, `else`, `switch`, `case`, `default`, `for`, `while`, `do`, `break`, `continue`, `try`, `catch`, `finally`, `throw`, `struct`, `import`, `as`, `true`, `false`, `null`), operator satu/dua karakter.
   - Out of Scope: parsing AST, evaluasi ekspresi, HTTP keyword (`serve`/`route` belum aktif di fase ini).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.2.0` | 20 |
   | `include/token.h` | Baru | Enum `TokenType`, struct `Token` (`start`, `length`, `line`, `col`), `token_type_name()` | 100 |
   | `include/lexer.h` | Baru | Struct `Lexer` dan fungsi `lexer_init`/`lexer_next` | 35 |
   | `src/lexer.c` | Baru | Scanner zero-copy, escape sequence validator, komentar `//` dan `/* */` | 280 |
   | `tests/test_lexer.c` | Baru | Uji semua token, posisi `line`/`col`, komentar, string/char tak tertutup | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF leksikal:
     ```ebnf
     INT_LIT    = DIGIT { DIGIT } ;
     FLOAT_LIT  = DIGIT { DIGIT } "." DIGIT { DIGIT } ;
     STRING_LIT = '"' { ESCAPE | [^"\\\n] } '"' ;
     CHAR_LIT   = "'" ( ESCAPE | [^'\\\n] ) "'" ;
     ESCAPE     = "\" ( "n" | "r" | "t" | "\\" | '"' | "'" | "0" ) ;
     IDENT      = ( ALPHA | "_" ) { ALNUM | "_" } ;
     ```
   - `typedef struct { TokenType type; const char *start; size_t length; int line; int col; } Token;`.
   - Kepemilikan memori: zero-copy, seluruh `Token.start` menunjuk langsung ke `SourceBuffer.data` yang dimiliki caller.
   - Edge case wajib: komentar blok `/* ...` tak tertutup mengembalikan `TOKEN_ERROR` di baris awal komentar; literal string melintasi newline atau tak tertutup mengembalikan `TOKEN_ERROR`; `char` kosong (`''`) atau lebih dari satu karakter (`'ab'`) mengembalikan `TOKEN_ERROR`; `123.` tanpa digit pecahan tidak dipecah diam-diam menjadi float valid.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Semua 5 file manifest + pembaruan `Makefile` (`SRC` dan `test_lexer`). Jika panjang, kirim `Bagian 1/2: include/* + Makefile`, `Bagian 2/2: src/lexer.c + tests/test_lexer.c`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - Program `examples/lex_sample.zvk`:
     ```text
     // contoh literal dan komentar
     let x: int = 42;
     let msg: string = "halo";
     ```
   - Transkrip test:
     ```text
     $ ./build/test_lexer
     [OK] test_lexer: 14 cases passed
     ```
   - Kasus error (string tak tertutup di baris 1 kolom 10):
     ```text
     1:10 [SYNTAX] unterminated string literal
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_lexer
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua keyword, operator 1/2 karakter, komentar `//` dan `/* */`, dan literal teruji.
   - [ ] Posisi `line` dan `col` akurat (berbasis 1) pada input multi-baris dengan `\r\n` dan `\n`.
   - [ ] `src/lexer.c <= 300 LOC`.
   - Commit: `feat(lexer): add zero-copy C11 lexer with line/col tracking and literals` | Tag: `v0.2.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.2.0` sesuai manifest file di `ROADMAP.md`. Kirim utuh `include/token.h`, `include/lexer.h`, `src/lexer.c`, `include/version.h`, `tests/test_lexer.c`, dan `Makefile`. Pastikan `src/lexer.c <= 300 LOC`. Jika perlu, bagi menjadi 2 bagian utuh.

---

### `v0.2.1`: Mode `--dump-tokens` & Pelaporan Error Leksikal Berposisi

1. **Identitas Versi:** `v0.2.1` | Fase 1 | `[Done]` | Dependensi: `v0.2.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengintegrasikan lexer ke CLI sehingga pengguna dan agent bisa memeriksa hasil tokenisasi file `.zvk` langsung dari terminal menggunakan `--dump-tokens`.
   - In Scope: flag `--dump-tokens` di `src/cli.c`, fungsi `token_dump_stream()` di `src/token_util.c`, integrasi `src/main.c` dengan `file_loader` + `lexer` + `diag`.
   - Out of Scope: parser AST, eksekusi program.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.2.1` | 20 |
   | `src/token_util.c` | Baru | `token_type_name()` dan `token_dump_stream()` | 110 |
   | `src/cli.c` | Ubah | Mengenali flag `--dump-tokens <file.zvk>` | 140 |
   | `src/main.c` | Ubah | Menjalankan dump token dan mencetak `Diagnostic` pada `TOKEN_ERROR` | 85 |
   | `tests/test_dump_tokens.c` | Baru | Uji output format token dan exit code `4` pada error leksikal | 95 |

4. **Spesifikasi Teknis Mendalam:**
   - Format satu baris output: `<line>:<col>  <TOKEN_TYPE>  <lexeme>`.
   - Signature: `int token_dump_stream(const SourceBuffer *buf, FILE *out, Diagnostic *err);`.
   - Kepemilikan memori: tidak menyimpan array token di heap; memproses secara streaming dari `Lexer`.
   - Edge case wajib: file kosong mencetak satu baris `1:1  TOKEN_EOF  ""` dan exit `0`; karakter ilegal `@` mencetak error dengan caret `^` dan exit code `EXIT_SYNTAX` (`4`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Semua 5 file manifest + pembaruan `Makefile` (`SRC` dan `test_dump_tokens`).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --dump-tokens examples/lex_sample.zvk
   2:1   TOKEN_LET     let
   2:5   TOKEN_IDENT   x
   2:6   TOKEN_COLON   :
   2:8   TOKEN_IDENT   int
   2:12  TOKEN_ASSIGN  =
   2:14  TOKEN_INT     42
   2:16  TOKEN_SEMI    ;
   ...
   4:1   TOKEN_EOF     ""
   (exit code: 0)
   ```
   - Kasus error:
   ```text
   $ ./build/zevqir --dump-tokens examples/bad_char.zvk
   [ERR] examples/bad_char.zvk:1:5: [SYNTAX] unexpected character '@'
     1 | let @ = 1;
       |     ^
   (exit code: 4)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   ./build/zevqir --dump-tokens examples/lex_sample.zvk
   valgrind --leak-check=full --error-exitcode=1 ./build/zevqir --dump-tokens examples/lex_sample.zvk
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `--dump-tokens` mencetak token terurut beserta `line:col`.
   - [ ] `TOKEN_ERROR` berhenti rapi dengan caret `^` dan exit code `4`.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(cli): add --dump-tokens mode with positioned lexical errors` | Tag: `v0.2.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.2.1` sesuai manifest file di `ROADMAP.md`. Tulis utuh `include/version.h`, `src/token_util.c`, `src/cli.c`, `src/main.c`, `tests/test_dump_tokens.c`, dan `Makefile`.

---

### `v0.2.2`: Parser Recursive-Descent Awal, AST Dasar & `--dump-ast`

1. **Identitas Versi:** `v0.2.2` | Fase 1 | `[Done]` | Dependensi: `v0.2.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: membangun struktur AST terkelola dan parser recursive-descent dasar untuk ekspresi literal, binary/unary, deklarasi `let`/`const` awal, dan statement ekspresi, lengkap dengan mode `--dump-ast`.
   - In Scope: `include/ast.h`, `src/ast.c`, `include/parser.h`, `src/parser.c`, flag `--dump-ast`, pembaruan test parser otomatis (`make test`).
   - Out of Scope: evaluasi nilai runtime, `if`/`else`, `switch`, loop, fungsi, HTTP.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.2.2` | 20 |
   | `include/ast.h` | Baru | Enum `AstKind`, union node AST, struct `AstNode` & `AstProgram` | 120 |
   | `src/ast.c` | Baru | Konstruktor, `ast_free()`, dan `ast_dump()` ASCII berindentasi | 220 |
   | `include/parser.h` | Baru | Struct `Parser` dan `parser_parse_program()` | 40 |
   | `src/parser.c` | Baru | Recursive-descent parser dengan presedens ekspresi dasar dan sinkronisasi error | 280 |
   | `src/main.c` | Ubah | Integrasi `--dump-ast <file.zvk>` | 110 |
   | `tests/test_parser.c` | Ubah | Ganti test lama dengan suite AST & kasus syntax error | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF v0.2.2:
     ```ebnf
     program    = { stmt } EOF ;
     stmt       = var_decl | expr_stmt ;
     var_decl   = ( "let" | "const" ) IDENT [ ":" IDENT ] "=" expr ";" ;
     expr_stmt  = expr ";" ;
     expr       = assignment ;
     primary    = INT_LIT | FLOAT_LIT | STRING_LIT | CHAR_LIT | "true" | "false" | "null" | IDENT | "(" expr ")" ;
     ```
   - `typedef struct AstNode AstNode;` dengan `AstKind kind; int line; int col;` dan union untuk `literal`, `binary`, `unary`, `var_decl`, `expr_stmt`.
   - Kepemilikan memori: setiap `AstNode` dan string di dalamnya dimiliki `AstProgram`; satu panggilan `ast_program_free(&prog)` membebaskan seluruh pohon secara rekursif.
   - Edge case wajib: batas kedalaman rekursi parser (`MAX_PARSE_DEPTH = 128`) untuk mencegah stack overflow pada input `((((...))))`; titik koma `;` hilang melaporkan lokasi token sebelumnya; tanda kurung tidak ditutup mengembalikan `EXIT_SYNTAX`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi menjadi 2 batch: `Bagian 1/2: include/version.h, include/ast.h, include/parser.h, src/ast.c`, `Bagian 2/2: src/parser.c, src/main.c, tests/test_parser.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --dump-ast examples/lex_sample.zvk
   Program
     VarDecl let x : int
       Int(42)
     VarDecl let msg : string
       String("halo")
   (exit code: 0)
   ```
   - Kasus error:
   ```text
   $ ./build/zevqir --dump-ast examples/missing_semi.zvk
   [ERR] examples/missing_semi.zvk:1:12: [SYNTAX] expected ';' after variable declaration
     1 | let x = 10
       |            ^
   (exit code: 4)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_parser
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] AST terbebas 100% tanpa leak pada input valid maupun error di tengah parsing.
   - [ ] Guard `MAX_PARSE_DEPTH` aktif dan teruji.
   - [ ] `src/parser.c <= 300 LOC`.
   - Commit: `feat(parser): add recursive-descent parser, AST nodes, and --dump-ast` | Tag: `v0.2.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.2.2` sesuai manifest file di `ROADMAP.md`. Kirim kode utuh dalam 2 bagian (`Bagian 1/2` header + `src/ast.c`, `Bagian 2/2` `src/parser.c` + `src/main.c` + `tests/test_parser.c` + `Makefile`). Tanpa stub atau `// TODO`.

---

## Fase 2: Tipe Data, Variabel, Konstanta, Operator & Evaluasi Ekspresi (`v0.3.x`)

### `v0.3.0`: Sistem Tipe Statis Ringan & Nilai Runtime

1. **Identitas Versi:** `v0.3.0` | Fase 2 | `[Done]` | Dependensi: `v0.2.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mendefinisikan representasi tipe (`ZType`) dan nilai runtime (`ZValue`) untuk `int`, `float`, `bool`, `char`, `string`, dan `null`, lengkap dengan fungsi perbandingan, cetak nilai, dan pembersihan memori string.
   - In Scope: `include/types.h`, `src/types.c`, `include/value.h`, `src/value.c`, penanganan escape sequence pada literal `string` dan `char`.
   - Out of Scope: environment variabel, scope, operator aritmatika/logika, kontrol alur, I/O `stdin`, HTTP.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.3.0` | 20 |
   | `include/types.h` | Baru | Enum `ZTypeKind` dan helper `type_name()`, `type_from_name()` | 50 |
   | `src/types.c` | Baru | Pemetaan nama tipe dan aturan kecocokan tipe dasar | 100 |
   | `include/value.h` | Baru | Struct `ZValue` tagged union (`int64_t`, `double`, `bool`, `char`, `ZString*`) | 75 |
   | `src/value.c` | Baru | Konstruktor, `value_clone()`, `value_free()`, `value_format()` | 210 |
   | `tests/test_value.c` | Baru | Uji clone/free string, escape `\n`/`\t`/`\\`, perbandingan tipe | 140 |

4. **Spesifikasi Teknis Mendalam:**
   - `typedef enum { TYPE_UNKNOWN = 0, TYPE_INT, TYPE_FLOAT, TYPE_BOOL, TYPE_CHAR, TYPE_STRING, TYPE_NULL, TYPE_VOID } ZTypeKind;`.
   - `typedef struct { char *data; size_t len; size_t refcount; } ZString;` (atau copy-on-clone bila belum butuh refcount; pilih salah satu secara konsisten: di `v0.3.0` gunakan **ownership copy eksplisit** `value_clone()` agar bebas bug refcount).
   - Signature: `ZValue value_int(int64_t v);`, `ZValue value_float(double v);`, `ZValue value_bool(int v);`, `ZValue value_char(char c);`, `ZValue value_string(const char *s, size_t len);`, `ZValue value_null(void);`, `int value_format(const ZValue *v, char *buf, size_t size);`.
   - Kepemilikan memori: `value_string` menyalin byte ke heap; setiap `ZValue` bertipe `TYPE_STRING` wajib dibebaskan dengan `value_free(&v)`.
   - Edge case wajib: `float` `-0.0` diformat bersih sebagai `0.0`; `NaN`/`Inf` tidak memicu crash pada `value_format`; string kosong `""` valid (`len = 0`, `data[0] = '\0'`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Semua 6 file manifest + pembaruan `Makefile` (`SRC` dan `test_value`).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - Uji melalui unit test C11:
   ```text
   $ ./build/test_value
   [OK] int=42 float=3.14 bool=true char='A' string="halo\n" null=null
   [OK] test_value: 16 cases passed
   ```
   - Kasus error (nama tipe tak dikenal):
   ```text
   type_from_name("decimal") -> TYPE_UNKNOWN
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_value
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 6 tipe primitif + `null` dapat dibuat, di-clone, diformat, dan dibebaskan tanpa leak.
   - [ ] `value_format` menangani buffer terlalu kecil secara aman (tanpa overflow).
   - [ ] Nol warning `-Werror -pedantic`.
   - Commit: `feat(types): add core value representation and primitive type helpers` | Tag: `v0.3.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.3.0` sesuai manifest file di `ROADMAP.md`. Tulis utuh `include/types.h`, `src/types.c`, `include/value.h`, `src/value.c`, `include/version.h`, `tests/test_value.c`, dan `Makefile`.

---

### `v0.3.1`: Deklarasi Variabel (`let`/`const`), Lexical Scope & Konversi Tipe (`as`)

1. **Identitas Versi:** `v0.3.1` | Fase 2 | `[Done]` | Dependensi: `v0.3.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengimplementasikan tabel simbol berantai (`Env`) untuk lexical scoping, aturan `let` (mutable) vs `const` (immutable), type checking saat deklarasi/assignment, dan konversi tipe eksplisit `as`.
   - In Scope: `include/env.h`, `src/env.c`, `include/cast.h`, `src/cast.c`, dukungan node `as` di `ast.h`/`parser.c`.
   - Out of Scope: operator aritmatika/logika lengkap, blok `{}` if/loop, REPL.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.3.1` | 20 |
   | `include/env.h` | Baru | Struct `EnvEntry`, `Env` (parent pointer), fungsi `define`/`get`/`assign` | 60 |
   | `src/env.c` | Baru | Hash/dynamic table scope, cek `const`, cek redefinition, cek type mismatch | 220 |
   | `include/cast.h` | Baru | Deklarasi `value_cast(const ZValue *, ZTypeKind, ZValue *, Diagnostic *)` | 25 |
   | `src/cast.c` | Baru | Konversi eksplisit `int <-> float`, `int <-> bool`, `int -> char`, ke `string`, `string -> int/float` | 150 |
   | `tests/test_env.c` | Baru | Uji shadowing, mutasi `const`, assignment beda tipe, casting invalid | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF tambahan:
     ```ebnf
     cast_expr = unary [ "as" IDENT ] ;
     ```
   - `int env_define(Env *env, const char *name, ZTypeKind type, int is_const, ZValue val, Diagnostic *err);`.
   - `int env_assign(Env *env, const char *name, ZValue val, Diagnostic *err);`.
   - `EnvEntry *env_lookup(Env *env, const char *name);`.
   - Kepemilikan memori: `Env` memiliki salinan nama dan `ZValue` di setiap slot; `env_free()` membebaskan seluruh slot di scope tersebut (tanpa membebaskan `parent`).
   - Edge case wajib: redefinisi nama di scope yang sama gagal (`TYPE`); redefinisi di child scope (shadowing) diizinkan; assignment ke `const` gagal (`TYPE`); `const` tanpa inisializer gagal (`SYNTAX`); `"abc" as int` gagal (`TYPE`); `float` di luar rentang `int64_t` saat cast ke `int` gagal (`RUNTIME`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi menjadi 2 batch: `Bagian 1/2: include/env.h, include/cast.h, src/env.c, src/cast.c`, `Bagian 2/2: include/version.h, tests/test_env.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - Valid:
     ```text
     let count: int = 10;
     const pi: float = 3.14;
     let whole: int = pi as int;
     ```
   - Error (mutasi `const`):
     ```text
     [ERR] 4:1: [TYPE] cannot assign to const variable 'pi'
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_env
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Lexical scoping, shadowing, immutability `const`, dan type checking assignment lolos uji.
   - [ ] `value_cast` menolak konversi invalid dan overflow float->int.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(env): add scoped symbol table, const immutability, and explicit casts` | Tag: `v0.3.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.3.1` sesuai manifest file di `ROADMAP.md`. Tulis kode utuh `env`, `cast`, `tests/test_env.c`, `include/version.h`, dan `Makefile`.

---

### `v0.3.2`: Operator Aritmatika, Perbandingan, Logika, Unary & Evaluator Ekspresi

1. **Identitas Versi:** `v0.3.2` | Fase 2 | `[Done]` | Dependensi: `v0.3.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: melengkapi urutan presedens ekspresi dan membangun evaluator ekspresi (`eval_expr`) sehingga program `.zvk` dapat menghitung ekspresi kompleks dengan tipe yang benar.
   - In Scope: `+`, `-`, `*`, `/`, `%`, konkatenasi string dengan `+`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||` (short-circuit), `!`, unary `-`, assignment `=`, compound `+=`, `-=`, `*=`, `/=`, `%=`, dan pembaruan parser.
   - Out of Scope: `print`/`println`, `stdin`, REPL, `if`/`else`, `switch`, loop.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.3.2` | 20 |
   | `include/eval.h` | Baru | Struct `EvalContext` dan fungsi `eval_expr`/`eval_stmt` | 45 |
   | `src/eval_ops.c` | Baru | Evaluasi operator binary/unary, short-circuit, pembagian nol, overflow | 240 |
   | `src/eval.c` | Baru | Dispatch AST `var_decl`, `assign`, `expr_stmt`, `cast` | 180 |
   | `src/parser.c` | Ubah | Presedens penuh (`||`, `&&`, `==`, `<`, `+`, `*`, unary, `as`, assignment) | 290 |
   | `tests/test_eval.c` | Baru | Uji presedens, short-circuit, div-by-zero, overflow `int64_t`, konkatenasi string | 200 |

4. **Spesifikasi Teknis Mendalam:**
   - Presedens (rendah ke tinggi): `=`/`+=`.. -> `||` -> `&&` -> `==`/`!=` -> `<`/`<=`/`>`/`>=` -> `+`/`-` -> `*`/`/`/`%` -> unary (`!`, `-`) -> `as` -> primary.
   - Aturan tipe: `int op int -> int`; `int op float -> float` (promosi numerik); `string + string -> string`; `&&`/`||`/`!` wajib `bool`; `%` wajib `int`.
   - Signature: `int eval_expr(EvalContext *ctx, const AstNode *node, ZValue *out, Diagnostic *err);`.
   - Kepemilikan memori: `eval_expr` selalu menghasilkan `ZValue` yang dimiliki caller; bila gagal di tengah operasi binary, operand kiri dan kanan wajib langsung di-`value_free()`.
   - Edge case wajib: pembagian atau modulo oleh `0` (int maupun float) menghasilkan `DIAG_RUNTIME`; `INT64_MIN / -1` dan overflow `+`/`-`/`*` pada `int64_t` dideteksi (tidak UB); short-circuit `false && (1/0 == 0)` mengembalikan `false` tanpa error.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi menjadi 2 batch: `Bagian 1/2: include/eval.h, src/eval_ops.c, src/eval.c`, `Bagian 2/2: src/parser.c, include/version.h, tests/test_eval.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - Uji `test_eval`:
   ```text
   $ ./build/test_eval
   [OK] 2 + 3 * 4 == 14
   [OK] false && (1 / 0 == 0) == false
   [OK] "Zevqir " + "0.3.2" == "Zevqir 0.3.2"
   [OK] 10 / 0 -> [RUNTIME] division by zero
   [OK] test_eval: 22 cases passed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_eval
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Seluruh operator dan urutan presedens teruji, termasuk short-circuit dan overflow `int64_t`.
   - [ ] `src/parser.c` dan `src/eval_ops.c` masing-masing `<= 300 LOC`.
   - [ ] ASan/UBSan dan Valgrind nol error/leak.
   - Commit: `feat(eval): implement operators, precedence, and expression evaluator` | Tag: `v0.3.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.3.2` sesuai manifest file di `ROADMAP.md`. Bagi pengiriman kode utuh menjadi 2 bagian (`Bagian 1/2` evaluator, `Bagian 2/2` parser + test + Makefile). Dilarang menggunakan UB signed overflow.

---

## Fase 3: Output Terminal, Input Interaktif & Mode REPL (`v0.4.x`)

### `v0.4.0`: Eksekusi `zevqir run <file.zvk>` dengan `print`, `println` & Format Output

1. **Identitas Versi:** `v0.4.0` | Fase 3 | `[Done]` | Dependensi: `v0.3.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengaktifkan alur penuh `zevqir run <file.zvk>` di terminal seperti menjalankan program Java sederhana, lengkap dengan fungsi output `print()` dan `println()` yang langsung mengalir ke `stdout`.
   - In Scope: built-in `print(args...)` dan `println(args...)`, dukungan node call ekspresi dasar di AST/parser, eksekusi program di `src/main.c`, contoh `examples/hello.zvk`.
   - Out of Scope: input `stdin` (`Scanner`), REPL, fungsi buatan user (`fn`), HTTP.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.4.0` | 20 |
   | `include/builtins_io.h` | Baru | Deklarasi dispatch `builtin_io_call()` | 30 |
   | `src/builtins_io.c` | Baru | Implementasi `print`, `println` (multi-argumen, flush real-time) | 120 |
   | `src/eval.c` | Ubah | Menangani `AST_CALL` untuk built-in I/O | 210 |
   | `src/main.c` | Ubah | Menjalankan `zevqir run <file.zvk>` dari loader -> lexer -> parser -> eval | 140 |
   | `examples/hello.zvk` | Baru | Program contoh variabel, aritmatika, dan `println` | 15 |
   | `tests/test_run_io.sh` | Baru | Script uji E2E output stdout dan exit code | 50 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF tambahan: `call_expr = IDENT "(" [ expr { "," expr } ] ")" ;`.
   - Perilaku: `print(a, b)` mencetak representasi string setiap argumen dipisah spasi tanpa newline dan memanggil `fflush(stdout)`. `println()` tanpa argumen mencetak `\n`.
   - Kepemilikan memori: argumen sementara dibebaskan segera setelah dicetak; buffer format tumbuh atau dicetak bertahap untuk string panjang.
   - Edge case wajib: `print(null)` mencetak `null`; `print('Z')` mencetak `Z` (tanpa tanda kutip); fungsi tak dikenal `foo()` mengembalikan `DIAG_RUNTIME` dengan pesan jelas.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 7 file manifest + pembaruan `Makefile` (`SRC`, target `test`).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - `examples/hello.zvk`:
     ```text
     let nama: string = "Akmal";
     let tahun: int = 2026;
     println("Halo,", nama, "| Tahun:", tahun);
     println("2 + 3 * 4 =", 2 + 3 * 4);
     ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/hello.zvk
     Halo, Akmal | Tahun: 2026
     2 + 3 * 4 = 14
     (exit code: 0)
     ```
   - Error (fungsi tak dikenal):
     ```text
     $ ./build/zevqir run examples/bad_call.zvk
     [ERR] examples/bad_call.zvk:1:1: [RUNTIME] unknown function 'unknown_fn'
     (exit code: 6)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   ./build/zevqir run examples/hello.zvk
   bash tests/test_run_io.sh
   valgrind --leak-check=full --error-exitcode=1 ./build/zevqir run examples/hello.zvk
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `zevqir run examples/hello.zvk` mencetak output sesuai ekspektasi tanpa buffering tertahan.
   - [ ] `tests/test_run_io.sh` lolos untuk kasus sukses dan error.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(runtime): enable zevqir run with print and println built-ins` | Tag: `v0.4.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.4.0` sesuai manifest file di `ROADMAP.md`. Tulis utuh semua file termasuk `examples/hello.zvk`, `tests/test_run_io.sh`, dan pembaruan `Makefile`.

---

### `v0.4.1`: Input Interaktif `stdin` Bervalidasi Tipe (Alur `Scanner`)

1. **Identitas Versi:** `v0.4.1` | Fase 3 | `[Done]` | Dependensi: `v0.4.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menambahkan pembacaan input interaktif dari terminal (setara alur `Scanner` di Java) dengan validasi tipe ketat dan pesan error yang tidak membiarkan sampah di buffer `stdin`.
   - In Scope: `readLine([prompt])`, `readInt([prompt])`, `readFloat([prompt])`, `readBool([prompt])` di `src/builtins_stdin.c`, contoh `examples/scanner.zvk`.
   - Out of Scope: REPL, kontrol alur `if`/`else`/`switch`/`loop`.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.4.1` | 20 |
   | `include/builtins_stdin.h` | Baru | Deklarasi handler `builtin_stdin_call()` | 25 |
   | `src/builtins_stdin.c` | Baru | Pembaca baris dinamis (`fgets` loop), trim `\r\n`, parser `strtoll`/`strtod`/bool ketat | 220 |
   | `src/builtins_io.c` | Ubah | Rute panggilan `read*` ke `builtin_stdin_call()` | 140 |
   | `examples/scanner.zvk` | Baru | Program interaktif membaca nama, umur, IPK, dan status aktif | 20 |
   | `tests/test_stdin.sh` | Baru | Pipe test valid, input salah, dan EOF | 70 |

4. **Spesifikasi Teknis Mendalam:**
   - Jika argumen `prompt` (opsional, bertipe `string`) diberikan, cetak ke `stdout` lalu `fflush(stdout)` sebelum membaca `stdin`.
   - Validasi ketat:
     - `readInt()`: tolak string kosong, spasi-saja, karakter ekstra (`"12abc"`), atau overflow `int64_t` (`errno == ERANGE`).
     - `readFloat()`: tolak `NaN`/`Inf` jika tidak diinginkan, tolak trailing garbage.
     - `readBool()`: terima `true`/`false` (case-insensitive) atau `1`/`0`, tolak lainnya.
   - Kepemilikan memori: buffer baris sementara selalu di-`free()` sebelum kembali, termasuk saat EOF atau error parsing.
   - Edge case wajib: `EOF` (`Ctrl+D`) menghasilkan `DIAG_IO` dengan pesan `unexpected EOF on stdin`; baris input lebih panjang dari 1024 byte tetap terbaca utuh tanpa terpotong.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 6 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - `examples/scanner.zvk`:
     ```text
     let nama: string = readLine("Nama: ");
     let umur: int = readInt("Umur: ");
     let ipk: float = readFloat("IPK: ");
     let aktif: bool = readBool("Aktif (true/false): ");
     println("Ringkasan:", nama, umur, ipk, aktif);
     ```
   - Transkrip sukses:
     ```text
     $ printf "Akmal\n21\n3.85\ntrue\n" | ./build/zevqir run examples/scanner.zvk
     Nama: Umur: IPK: Aktif (true/false): Ringkasan: Akmal 21 3.85 true
     (exit code: 0)
     ```
   - Transkrip error input invalid:
     ```text
     $ printf "Akmal\nbukan_angka\n" | ./build/zevqir run examples/scanner.zvk
     [ERR] examples/scanner.zvk:2:17: [TYPE] invalid integer input 'bukan_angka'
     (exit code: 5)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_stdin.sh
   printf "Akmal\n21\n3.85\ntrue\n" | valgrind --leak-check=full --error-exitcode=1 ./build/zevqir run examples/scanner.zvk
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 4 fungsi `read*` teruji via pipe (valid, kosong, invalid, EOF, baris > 1024 byte).
   - [ ] Tidak ada buffer sisa antar pemanggilan `read*`.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(io): add typed interactive stdin readers (readLine/Int/Float/Bool)` | Tag: `v0.4.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.4.1` sesuai manifest file di `ROADMAP.md`. Tulis utuh `builtins_stdin.{h,c}`, update `builtins_io.c`, `examples/scanner.zvk`, `tests/test_stdin.sh`, dan `Makefile`.

---

### `v0.4.2`: Mode REPL Interaktif (`zevqir` / `zevqir repl`)

1. **Identitas Versi:** `v0.4.2` | Fase 3 | `[Done]` | Dependensi: `v0.4.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menghadirkan read-eval-print loop interaktif langsung di terminal dengan state variabel persisten antar baris, dukungan input multi-baris `{ ... }`, dan perintah sesi.
   - In Scope: `include/repl.h`, `src/repl.c`, `src/repl_cmd.c`, perintah sesi `.help`, `.vars`, `.type <nama>`, `.clear`, `.exit`, prompt ASCII (`zvk> ` dan `...> `).
   - Out of Scope: library eksternal readline/ncurses, tab completion kompleks, syntax highlighting.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.4.2` | 20 |
   | `include/repl.h` | Baru | Deklarasi `repl_run(void)` dan state `ReplSession` | 35 |
   | `src/repl_cmd.c` | Baru | Eksekusi `.help`, `.vars`, `.type`, `.clear`, `.exit` | 150 |
   | `src/repl.c` | Baru | Loop baca baris, pelacak kedalaman `{}` untuk multi-baris, eval persisten, cetak nilai | 240 |
   | `src/main.c` | Ubah | Menjalankan `repl_run()` bila tanpa argumen atau dengan `repl` | 155 |
   | `tests/test_repl.sh` | Baru | Uji sesi REPL piped (variabel persisten, `.vars`, `.type`, `.clear`, error recovery) | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - Prompt: `zvk> ` untuk statement baru, `...> ` saat kedalaman `{` > `}` atau tanda kutip belum ditutup.
   - State: satu `Env` root bertahan selama sesi hingga `.clear` atau `.exit`.
   - Error pada satu baris **tidak** mematikan sesi REPL dan tidak merusak variabel yang sudah ada.
   - Evaluasi ekspresi tanpa `;` di REPL tetap diizinkan sebagai kemudahan interaktif (tambahkan `;` secara internal hanya bila tidak berakhir `;` dan bukan blok `{}`).
   - Kepemilikan memori: setiap baris AST dibebaskan setelah dievaluasi; `Env` dibebaskan penuh saat `.clear` atau keluar.
   - Edge case wajib: `EOF` (`Ctrl+D`) keluar rapi dengan exit code `0`; `.type tidak_ada` mencetak `[ERR] undefined variable 'tidak_ada'`; baris kosong/spasi saja diabaikan.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 6 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir
   Zevqir v0.4.2 REPL (type .help for commands, .exit to quit)
   zvk> let a = 10
   zvk> let b = a * 2 + 5
   zvk> b
   25
   zvk> .type b
   b : int
   zvk> .vars
   a : int = 10
   b : int = 25
   zvk> .exit
   (exit code: 0)
   ```
   - Error recovery:
   ```text
   zvk> 10 / 0
   [ERR] <repl>:1:4: [RUNTIME] division by zero
   zvk> a
   10
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_repl.sh
   printf "let x = 7\nx * 3\n.vars\n.exit\n" | valgrind --leak-check=full --error-exitcode=1 ./build/zevqir repl
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 5 perintah sesi (`.help`, `.vars`, `.type`, `.clear`, `.exit`) berfungsi.
   - [ ] Error syntax/type/runtime tidak menghentikan sesi REPL.
   - [ ] `valgrind` nol leak saat keluar via `.exit` maupun `EOF`.
   - Commit: `feat(repl): add interactive REPL with multi-line blocks and session commands` | Tag: `v0.4.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.4.2` sesuai manifest file di `ROADMAP.md`. Tulis utuh `repl.h`, `repl_cmd.c`, `repl.c`, update `main.c`, `tests/test_repl.sh`, dan `Makefile`.

---

## Fase 4: Kontrol Alur: `if`/`else`, `switch`, dan Perulangan (`v0.5.x`)

### `v0.5.0`: Blok `{}` Ber-Scope Leksikal, `if`/`else if`/`else` & Ternary `?:`

1. **Identitas Versi:** `v0.5.0` | Fase 4 | `[Done]` | Dependensi: `v0.4.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengaktifkan percabangan kondisional dan blok kode dengan scope leksikal penuh.
   - In Scope: statement blok `{ ... }`, `if (cond) stmt [else stmt]`, rantai `else if`, ekspresi ternary `cond ? a : b`, dukungan di parser, AST, dan evaluator.
   - Out of Scope: `switch`, perulangan, fungsi.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.5.0` | 20 |
   | `include/ast.h` | Ubah | Tambah `AST_BLOCK`, `AST_IF`, `AST_TERNARY` | 150 |
   | `src/parser_stmt.c` | Baru | Pisahkan parsing statement/blok/`if` agar `src/parser.c <= 300 LOC` | 220 |
   | `src/eval_ctrl.c` | Baru | Evaluasi blok ber-scope, `if`/`else`, dan ternary | 170 |
   | `examples/grade.zvk` | Baru | Program interaktif nilai huruf dengan `readInt` + `if`/`else if`/`else` | 25 |
   | `tests/test_if.c` | Baru | Uji nested `if`, dangling else, scoping blok, ternary type mismatch | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     block    = "{" { stmt } "}" ;
     if_stmt  = "if" "(" expr ")" stmt [ "else" stmt ] ;
     ternary  = logic_or [ "?" expr ":" ternary ] ;
     ```
   - Kondisi `if` dan ternary **wajib bertipe `bool`** (tidak ada truthy/falsy implisit dari `int` atau `string`).
   - Pada ternary `cond ? a : b`, tipe hasil cabang `a` dan `b` harus sama (atau promosi `int`/`float` eksplisit).
   - Kepemilikan memori: setiap `AST_BLOCK` membuat `Env` lokal di stack/heap yang selalu di-`env_free()` saat blok keluar (normal maupun error).
   - Edge case wajib: variabel lokal di dalam blok `if` tidak bocor ke luar; hanya cabang yang dipilih yang dievaluasi (tidak mengevaluasi cabang mati).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/ast.h, include/version.h, src/parser_stmt.c, src/eval_ctrl.c`, `Bagian 2/2: src/parser.c (update bila perlu), examples/grade.zvk, tests/test_if.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - `examples/grade.zvk`:
     ```text
     let nilai: int = readInt("Masukkan nilai (0-100): ");
     let grade: string = "";
     if (nilai >= 85) { grade = "A"; }
     else if (nilai >= 70) { grade = "B"; }
     else if (nilai >= 55) { grade = "C"; }
     else { grade = "D"; }
     println("Grade:", grade, "|", nilai >= 55 ? "LULUS" : "ULANG");
     ```
   - Transkrip:
     ```text
     $ printf "78\n" | ./build/zevqir run examples/grade.zvk
     Masukkan nilai (0-100): Grade: B | LULUS
     (exit code: 0)
     ```
   - Error:
     ```text
     [ERR] 1:5: [TYPE] condition in 'if' must be bool, got int
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   printf "78\n" | ./build/zevqir run examples/grade.zvk
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_if
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Lexical scoping blok, `if`/`else if`/`else`, dangling else, dan ternary lolos uji.
   - [ ] Kondisi non-`bool` ditolak sebagai `TYPE` error.
   - [ ] Semua file sumber `<= 300 LOC`.
   - Commit: `feat(ctrl): add lexical blocks, if/else chains, and ternary expressions` | Tag: `v0.5.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.5.0` sesuai manifest file di `ROADMAP.md`. Pecah parser statement ke `src/parser_stmt.c` agar setiap file tetap `<= 300 LOC`.

---

### `v0.5.1`: `switch` / `case` / `default` dengan Aturan `break` Ketat

1. **Identitas Versi:** `v0.5.1` | Fase 4 | `[Done]` | Dependensi: `v0.5.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menyediakan statement `switch` yang jelas dan aman dari bug fallthrough tak sengaja.
   - In Scope: `switch (expr) { case <lit>: ... break; default: ... }`, aturan tipe diskret yang diizinkan (`int`, `char`, `string`, `bool`), deteksi duplicate `case`, larangan fallthrough implisit (case non-kosong wajib ditutup `break` atau `return`/`throw`).
   - Out of Scope: pattern matching lanjutan, range case, loop.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.5.1` | 20 |
   | `include/ast.h` | Ubah | Tambah `AST_SWITCH`, `AstCase`, `AST_BREAK` | 180 |
   | `src/parser_stmt.c` | Ubah | Parsing `switch`, `case`, `default`, `break` | 280 |
   | `src/eval_ctrl.c` | Ubah | Evaluasi `switch`, cek duplikat, aturan break/fallthrough | 250 |
   | `examples/menu.zvk` | Baru | Menu interaktif berbasis `readInt` + `switch` | 25 |
   | `tests/test_switch.c` | Baru | Uji `int`/`char`/`string`, `default`, duplicate case, fallthrough error | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     switch_stmt = "switch" "(" expr ")" "{" { case_clause } [ default_clause ] "}" ;
     case_clause = "case" expr ":" { stmt } ;
     default_clause = "default" ":" { stmt } ;
     ```
   - Aturan ketat:
     - Tipe ekspresi `switch` dan setiap label `case` harus sama dan termasuk `{int, char, string, bool}` (`float` dan `null` ditolak sebagai `TYPE`).
     - Label `case` kosong berurutan (`case 1: case 2: println("ok"); break;`) diizinkan untuk pengelompokan.
     - `case` non-kosong **tanpa** `break;` di akhir ditolak sebagai `SYNTAX` (mencegah fallthrough implisit).
     - Duplikat nilai `case` dalam satu `switch` ditolak sebagai `SYNTAX`.
   - Kepemilikan memori: `AstCase` array dimiliki `AST_SWITCH` dan dibebaskan penuh oleh `ast_free()`.
   - Edge case wajib: `break;` di luar `switch` (atau loop di v0.5.2) ditolak sebagai `SYNTAX`; `switch` tanpa `default` yang tidak cocok melanjutkan eksekusi tanpa error.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 6 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - `examples/menu.zvk`:
     ```text
     let pilih: int = readInt("Pilih menu (1-3): ");
     switch (pilih) {
       case 1:
         println("Tambah data");
         break;
       case 2:
         println("Lihat data");
         break;
       case 3:
         println("Keluar");
         break;
       default:
         println("Menu tidak valid");
         break;
     }
     ```
   - Transkrip:
     ```text
     $ printf "2\n" | ./build/zevqir run examples/menu.zvk
     Pilih menu (1-3): Lihat data
     (exit code: 0)
     ```
   - Error (fallthrough implisit):
     ```text
     [ERR] 4:5: [SYNTAX] non-empty switch case must end with 'break'
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   printf "2\n" | ./build/zevqir run examples/menu.zvk
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_switch
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `switch` mendukung `int`, `char`, `string`, `bool` dan menolak `float`.
   - [ ] Fallthrough implisit, duplicate case, dan `break` di luar konteks semuanya ditolak.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(ctrl): add switch/case/default with strict break and type rules` | Tag: `v0.5.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.5.1` sesuai manifest file di `ROADMAP.md`. Patuhi aturan `<= 300 LOC` dan sertakan test duplicate case serta larangan fallthrough implisit.

---

### `v0.5.2`: Loop `for`, `while`, `do-while`, `break`, `continue` & Guard Iterasi

1. **Identitas Versi:** `v0.5.2` | Fase 4 | `[Done]` | Dependensi: `v0.5.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: melengkapi kontrol alur iteratif dengan ketiga jenis loop standar (`for`, `while`, `do-while`), dukungan `break`/`continue`, serta guard batas iterasi untuk mencegah hang saat debugging.
   - In Scope: `while (cond) stmt`, `do stmt while (cond);`, `for (init; cond; update) stmt`, `break;`, `continue;`, flag opsional `--max-steps <N>`.
   - Out of Scope: `for-each` koleksi (masuk setelah `array` di `v0.6.1`), fungsi (`fn`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.5.2` | 20 |
   | `include/ast.h` | Ubah | Tambah `AST_WHILE`, `AST_DO_WHILE`, `AST_FOR`, `AST_CONTINUE` | 210 |
   | `src/parser_loop.c` | Baru | Parsing `for`, `while`, `do-while`, `continue` agar `parser_stmt.c <= 300 LOC` | 210 |
   | `src/eval_loop.c` | Baru | Eksekusi loop, sinyal kontrol `CTRL_BREAK`/`CTRL_CONTINUE`, step guard | 220 |
   | `examples/loops.zvk` | Baru | Demo `for`, `while`, `do-while`, `break`, dan `continue` | 30 |
   | `tests/test_loop.c` | Baru | Uji nested loop, `continue` tetap jalankan update `for`, max-steps guard | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     while_stmt    = "while" "(" expr ")" stmt ;
     do_while_stmt = "do" stmt "while" "(" expr ")" ";" ;
     for_stmt      = "for" "(" [ var_decl | expr ";" | ";" ] [ expr ] ";" [ expr ] ")" stmt ;
     ```
   - `ControlSignal` enum: `CTRL_NONE`, `CTRL_BREAK`, `CTRL_CONTINUE` (nantinya ditambah `CTRL_RETURN` dan `CTRL_THROW`).
   - Guard: default `max_steps = 0` (tak terbatas untuk CLI normal) atau dapat di-set lewat `--max-steps <N>` saat test agar infinite loop berhenti bersih dengan `DIAG_RUNTIME`.
   - Edge case wajib: `continue;` di dalam `for` tetap mengeksekusi bagian `update`; `do-while` selalu menjalankan body minimal 1 kali walau kondisi awal `false`; `continue;` di luar loop (termasuk di dalam `switch` saja) ditolak sebagai `SYNTAX`; scope variabel init `for (let i = 0; ...)` terisolasi di dalam loop.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/ast.h, src/parser_loop.c, src/eval_loop.c`, `Bagian 2/2: include/version.h, examples/loops.zvk, tests/test_loop.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   - `examples/loops.zvk`:
     ```text
     let sum: int = 0;
     for (let i: int = 1; i <= 5; i += 1) {
       if (i == 3) { continue; }
       sum += i;
     }
     println("sum =", sum);
     ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/loops.zvk
     sum = 12
     (exit code: 0)
     ```
   - Error guard:
     ```text
     $ ./build/zevqir run examples/inf.zvk --max-steps 1000
     [ERR] examples/inf.zvk:1:1: [RUNTIME] exceeded max execution steps (1000)
     (exit code: 6)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   ./build/zevqir run examples/loops.zvk
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_loop
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `for`, `while`, `do-while`, `break`, `continue`, dan `--max-steps` lolos uji.
   - [ ] `continue` di `for` menjalankan `update` dengan benar.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(ctrl): add for, while, do-while loops with break, continue, and step guard` | Tag: `v0.5.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.5.2` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 2 batch utuh dan uji `continue` di `for` serta `--max-steps`.

---

## Fase 5: Fungsi, Rekursi, Koleksi Data & Built-in Stdlib Awal (`v0.6.x` sampai `v0.7.x`)

### `v0.6.0`: Deklarasi Fungsi (`fn`), Parameter, `return`, Rekursi & Stack Trace

1. **Identitas Versi:** `v0.6.0` | Fase 5 | `[Done]` | Dependensi: `v0.5.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengaktifkan modularisasi logika dalam file `.zvk` lewat fungsi bertipe, rekursi dengan batas kedalaman call stack, serta stack trace ASCII saat runtime error terjadi.
   - In Scope: `fn nama(p: tipe, ...) -> tipe { ... }`, `return [expr];`, fungsi rekursif, `CTRL_RETURN`, `CallFrame` stack trace (`MAX_CALL_DEPTH = 256`).
   - Out of Scope: closure/lambda, generic parameter, import antar file.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.6.0` | 20 |
   | `include/func.h` | Baru | Struct `ZFunc`, `CallFrame`, `FuncTable` | 65 |
   | `src/func.c` | Baru | Registrasi fungsi, lookup, cetak stack trace ASCII | 170 |
   | `src/parser_fn.c` | Baru | Parsing deklarasi `fn` dan `return` | 200 |
   | `src/eval_fn.c` | Baru | Pemanggilan fungsi, binding parameter, cek aritas/tipe return, stack guard | 230 |
   | `tests/test_fn.c` | Baru | Uji faktorial rekursif, tipe return salah, infinite recursion stack trace | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     fn_decl  = "fn" IDENT "(" [ param { "," param } ] ")" [ "->" IDENT ] block ;
     param    = IDENT ":" IDENT ;
     ret_stmt = "return" [ expr ] ";" ;
     ```
   - Signature: `int eval_call_user(EvalContext *ctx, const ZFunc *fn, const ZValue *args, size_t argc, ZValue *out, Diagnostic *err);`.
   - Kepemilikan memori: `FuncTable` menyimpan pointer ke node `AST_FN_DECL` yang hidup selama `AstProgram` hidup; setiap call membuat `Env` lokal dengan parent = root `Env` (lexical global scope, tidak ada dynamic scoping) dan membebaskannya saat return atau error.
   - Edge case wajib: aritas salah -> `TYPE`; return nilai pada fungsi `void` -> `TYPE`; fungsi non-`void` selesai tanpa `return` -> `RUNTIME`; rekursi melebihi `MAX_CALL_DEPTH` (`256`) -> `RUNTIME` disertai stack trace maksimal 16 frame teratas.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/func.h, src/func.c, src/parser_fn.c`, `Bagian 2/2: src/eval_fn.c, include/version.h, tests/test_fn.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   fn faktorial(n: int) -> int {
     if (n <= 1) { return 1; }
     return n * faktorial(n - 1);
   }
   println("5! =", faktorial(5));
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/fn.zvk
     5! = 120
     (exit code: 0)
     ```
   - Error rekursi tak berujung:
     ```text
     [ERR] examples/rec_err.zvk:2:10: [RUNTIME] stack overflow (max depth 256)
     Call stack:
       at bomb (examples/rec_err.zvk:2)
       at bomb (examples/rec_err.zvk:2)
     (exit code: 6)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_fn
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Rekursi, aritas, return `void`/non-`void`, dan stack trace teruji.
   - [ ] `MAX_CALL_DEPTH` mencegah segfault.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(fn): add typed functions, recursion, return handling, and stack traces` | Tag: `v0.6.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.6.0` sesuai manifest file di `ROADMAP.md`. Bagi pengiriman kode utuh menjadi 2 batch dan pastikan `MAX_CALL_DEPTH` mencetak stack trace ASCII.

---

### `v0.6.1`: Koleksi `array` (List Dinamis), Indexing & Bounds Check

1. **Identitas Versi:** `v0.6.1` | Fase 5 | `[Done]` | Dependensi: `v0.6.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menyediakan tipe koleksi berurut dinamis `array` dengan literal `[...]`, akses/ubah lewat indeks `a[i]`, bounds checking ketat, dan helper dasar.
   - In Scope: `TYPE_ARRAY`, struct `ZArray`, literal `[e1, e2]`, indexing `a[i]` dan `a[i] = v`, fungsi `len(a)`, `push(a, v)`, `pop(a)`.
   - Out of Scope: `map`, slicing `a[1:3]`, higher-order function (`map`/`filter`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.6.1` | 20 |
   | `include/array.h` | Baru | Struct `ZArray` (`items`, `len`, `cap`) dan API `array_*` | 45 |
   | `src/array.c` | Baru | Pertumbuhan kapasitas 2x, clone rekursif, free, bounds check | 160 |
   | `src/value.c` | Ubah | Format/clone/free untuk `TYPE_ARRAY` | 260 |
   | `tests/test_array.c` | Baru | Uji push/pop, index negatif/out-of-bounds, array bersarang | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     array_lit  = "[" [ expr { "," expr } ] "]" ;
     index_expr = postfix "[" expr "]" ;
     ```
   - `typedef struct { ZValue *items; size_t len; size_t cap; } ZArray;`.
   - Kepemilikan memori: `ZArray` memiliki setiap `ZValue` elemennya; `array_free()` memanggil `value_free()` pada setiap elemen sebelum `free(items)`.
   - Edge case wajib: indeks `< 0` atau `>= len` menghasilkan `DIAG_RUNTIME` (`index out of bounds`); `pop([])` pada array kosong menghasilkan `DIAG_RUNTIME`; indeks non-`int` menghasilkan `DIAG_TYPE`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + update `parser.c`/`eval.c` bila diperlukan (jaga `<= 300 LOC`) + `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let nums = [10, 20, 30];
   push(nums, 40);
   println("len =", len(nums), "last =", nums[3]);
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/array.zvk
     len = 4 last = 40
     (exit code: 0)
     ```
   - Error:
     ```text
     [ERR] examples/oob.zvk:2:9: [RUNTIME] array index 5 out of bounds (len 3)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_array
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Literal, indexing baca/tulis, `len`, `push`, `pop`, dan array bersarang lolos uji.
   - [ ] Out-of-bounds dan `pop` array kosong mengembalikan `RUNTIME` error tanpa crash.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(array): add dynamic arrays with indexing and bounds checks` | Tag: `v0.6.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.6.1` sesuai manifest file di `ROADMAP.md`. Tulis kode utuh dan pastikan `valgrind` nol leak untuk array bersarang.

---

### `v0.6.2`: Koleksi `map` (Dict String ke Value) & Iterasi Key-Value

1. **Identitas Versi:** `v0.6.2` | Fase 5 | `[Done]` | Dependensi: `v0.6.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menyediakan struktur pasangan key-value `map` (key bertipe `string`) sebagai fondasi data terstruktur dan JSON di Fase 6.
   - In Scope: `TYPE_MAP`, struct `ZMap`, literal `{"k": v}`, akses/ubah `m["k"]`, fungsi `has(m, k)`, `keys(m)`, `remove(m, k)`, `len(m)`.
   - Out of Scope: key non-string, serialization JSON (masuk di `v0.9.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.6.2` | 20 |
   | `include/map.h` | Baru | Struct `ZMapEntry`, `ZMap` dan API `map_*` | 50 |
   | `src/map.c` | Baru | Penyimpanan hash/open-addressing, rehash saat load > 0.7, clone/free | 240 |
   | `src/value.c` | Ubah | Format/clone/free untuk `TYPE_MAP` | 290 |
   | `tests/test_map.c` | Baru | Uji insert, overwrite, rehash > 64 key, `has`, `keys`, `remove` | 170 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     map_lit   = "{" [ map_entry { "," map_entry } ] "}" ;
     map_entry = STRING_LIT ":" expr ;
     ```
   - `keys(m)` mengembalikan `ZArray` berisi salinan seluruh key string aktif.
   - Kepemilikan memori: `ZMap` memiliki semua salinan key (`char *`) dan `ZValue`; overwrite key membebaskan nilai lama terlebih dahulu sebelum menyimpan yang baru.
   - Edge case wajib: lookup key yang tidak ada mengembalikan `DIAG_RUNTIME` (`key not found`) agar tidak diam-diam menyembunyikan typo; `has(m, k)` mengembalikan `bool` tanpa error; `remove` pada key yang tidak ada mengembalikan `false`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let user = {"name": "Akmal", "role": "dev"};
   println(user["name"], "has role:", has(user, "role"));
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/map.zvk
     Akmal has role: true
     (exit code: 0)
     ```
   - Error:
     ```text
     [ERR] examples/map_err.zvk:2:13: [RUNTIME] map key 'missing' not found
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_map
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Insert, overwrite, delete, rehash, `keys`, dan `has` teruji.
   - [ ] Key yang hilang dilaporkan eksplisit sebagai `RUNTIME` error.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(map): add string-keyed maps with rehash and lookup helpers` | Tag: `v0.6.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.6.2` sesuai manifest file di `ROADMAP.md`. Pastikan `ZMap` menangani rehash dan tombstone/delete dengan aman di `valgrind`.

---

### `v0.7.0`: Built-in Stdlib Awal (`str_*`, `math_*`, Konversi Tipe)

1. **Identitas Versi:** `v0.7.0` | Fase 5 | `[Done]` | Dependensi: `v0.6.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menambahkan fungsi built-in esensial untuk manipulasi string, matematika dasar (`-lm`), dan konversi tipe aman agar program terminal praktis dapat ditulis tanpa boilerplate panjang.
   - In Scope: `str_len`, `str_upper`, `str_lower`, `str_trim`, `str_contains`, `str_split`, `math_abs`, `math_sqrt`, `math_pow`, `math_floor`, `math_ceil`, `to_string`, `to_int`, `to_float`.
   - Out of Scope: regex, networking, cryptography, datetime lengkap.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.7.0` | 20 |
   | `include/builtins_std.h` | Baru | Deklarasi `builtin_std_call()` | 25 |
   | `src/builtins_str.c` | Baru | Fungsi `str_*` berbasis ASCII aman | 220 |
   | `src/builtins_math.c` | Baru | Fungsi `math_*` + konversi `to_*` | 180 |
   | `tests/test_stdlib.c` | Baru | Uji setiap built-in termasuk edge case (sqrt negatif, split delimiter kosong) | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - `Makefile`: tambahkan `-lm` saat linking.
   - `str_split(s, delim)`: mengembalikan `ZArray` berisi potongan `string`; jika `delim == ""` kembalikan `DIAG_RUNTIME`.
   - `math_sqrt(x)`: jika `x < 0` kembalikan `DIAG_RUNTIME` (`sqrt domain error`).
   - Kepemilikan memori: setiap `string` atau `array` baru dialokasikan fresh dan dimiliki caller.
   - Edge case wajib: `str_trim("   ")` menghasilkan `""`; `to_int("42x")` menghasilkan `DIAG_TYPE`; `str_split("a,b,", ",")` menghasilkan `["a", "b", ""]`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/builtins_std.h, src/builtins_str.c, src/builtins_math.c`, `Bagian 2/2: include/version.h, tests/test_stdlib.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let raw: string = "  zevqir,c11,linux  ";
   let parts = str_split(str_trim(raw), ",");
   println(str_upper(parts[0]), "len =", len(parts), "sqrt(16) =", math_sqrt(16));
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/stdlib.zvk
     ZEVQIR len = 3 sqrt(16) = 4.0
     (exit code: 0)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_stdlib
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 14 fungsi built-in teruji termasuk kasus error domain/tipe.
   - [ ] Linking `-lm` berjalan di `all`, `debug`, dan `test`.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(stdlib): add string, math, and conversion built-ins` | Tag: `v0.7.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.7.0` sesuai manifest file di `ROADMAP.md`. Jangan lupa tambahkan `-lm` di `Makefile` dan tangani domain error pada `math_sqrt` serta delimiter kosong di `str_split`.

---

### `v0.7.1`: Penanganan Error Terstruktur (`try` / `catch` / `finally` / `throw`)

1. **Identitas Versi:** `v0.7.1` | Fase 5 | `[Done]` | Dependensi: `v0.7.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan program `.zvk` menangkap dan memulihkan error runtime/type/I/O secara eksplisit tanpa langsung mematikan proses.
   - In Scope: `try { ... } catch (e) { ... } finally { ... }`, `throw expr;`, propagasi `CTRL_THROW` lintas fungsi dengan stack unwind aman, objek error `map` berisi `kind`, `message`, `line`.
   - Out of Scope: hierarchy class exception, custom exception type.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.7.1` | 20 |
   | `include/ast.h` | Ubah | Tambah `AST_TRY`, `AST_THROW` | 235 |
   | `src/parser_stmt.c` | Ubah | Parsing `try`/`catch`/`finally`/`throw` | 295 |
   | `src/eval_try.c` | Baru | Eksekusi `try`, tangkap `CTRL_THROW`, jaminan eksekusi `finally` | 190 |
   | `examples/try_catch.zvk` | Baru | Contoh tangkap pembagian nol dan `throw` manual | 25 |
   | `tests/test_try.c` | Baru | Uji nested try, re-throw dari catch, finally selalu jalan walau return | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     try_stmt   = "try" block [ "catch" "(" IDENT ")" block ] [ "finally" block ] ;
     throw_stmt = "throw" expr ";" ;
     ```
   - `try` wajib memiliki minimal `catch` atau `finally`.
   - Variabel `e` di `catch (e)` bertipe `map` dengan field `"kind"` (`"TYPE"`/`"RUNTIME"`/`"IO"`), `"message"`, dan `"line"`.
   - Kepemilikan memori: `EvalContext` menyimpan `ZValue pending_error` yang dibersihkan segera setelah ditangkap atau saat program berhenti.
   - Edge case wajib: `finally` tetap dieksekusi meskipun `try` menjalankan `return` atau `throw`; error baru yang dilempar dari `finally` menggantikan error sebelumnya; exception tak tertangkap keluar dengan `EXIT_RUNTIME` (`6`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/ast.h, src/parser_stmt.c, src/eval_try.c`, `Bagian 2/2: include/version.h, examples/try_catch.zvk, tests/test_try.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   try {
     let x = 10 / 0;
     println(x);
   } catch (e) {
     println("Tertangkap:", e["kind"], "-", e["message"]);
   } finally {
     println("Cleanup selesai");
   }
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/try_catch.zvk
     Tertangkap: RUNTIME - division by zero
     Cleanup selesai
     (exit code: 0)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_try
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `try`/`catch`/`finally`/`throw` lolos uji termasuk nested try dan unwind lintas fungsi.
   - [ ] Tidak ada leak pada `pending_error` saat exception ditangkap maupun tidak tertangkap.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(err): add try/catch/finally/throw with classified error objects` | Tag: `v0.7.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.7.1` sesuai manifest file di `ROADMAP.md`. Pastikan `finally` selalu dieksekusi dan `pending_error` dibebaskan tanpa leak.

---

## Fase 6: Modularitas, File I/O, Struct & JSON Engine (`v0.8.x` sampai `v0.9.x`)

### `v0.8.0`: Import/Module Antar File `.zvk` & Deteksi Circular Import

1. **Identitas Versi:** `v0.8.0` | Fase 6 | `[Done]` | Dependensi: `v0.7.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memecah program `.zvk` ke banyak file dengan `import "./helper.zvk";`, resolusi path relatif terhadap file pengimpor, caching module, dan pencegahan circular import.
   - In Scope: `include/module.h`, `src/module.c`, `AST_IMPORT`, deteksi siklus import (`IMPORT_LOADING` -> error).
   - Out of Scope: package manager eksternal, remote URL import, alias selective import kompleks.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.8.0` | 20 |
   | `include/module.h` | Baru | Struct `ModuleCache`, `ModuleState` (`LOADING`/`LOADED`) | 45 |
   | `src/module.c` | Baru | Resolusi path relatif (`realpath` / normalize), cache AST & export, cek siklus | 240 |
   | `src/eval.c` | Ubah | Menangani `AST_IMPORT` dengan cache modul | 250 |
   | `examples/mod_main.zvk` | Baru | Import `examples/mod_math.zvk` dan panggil fungsinya | 15 |
   | `tests/test_module.c` | Baru | Uji import berlapis, caching (hanya dieksekusi 1x), circular import error | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF: `import_stmt = "import" STRING_LIT ";" ;`.
   - Path resolusi: relatif terhadap direktori file yang memuat `import`; ekstensi `.zvk` wajib.
   - Kepemilikan memori: `ModuleCache` memiliki seluruh `SourceBuffer` dan `AstProgram` modul yang dimuat; dibebaskan sekaligus oleh `module_cache_free()` saat program selesai.
   - Edge case wajib: `a.zvk` import `b.zvk` lalu `b.zvk` import `a.zvk` menghasilkan `DIAG_RUNTIME` (`circular import detected`); file modul tidak ditemukan menghasilkan `DIAG_IO`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 6 file manifest + `examples/mod_math.zvk` + `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir run examples/mod_main.zvk
   hasil tambah = 42
   (exit code: 0)
   ```
   - Error siklus:
   ```text
   [ERR] examples/cyc_b.zvk:1:1: [RUNTIME] circular import detected: examples/cyc_a.zvk
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_module
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Import relatif, deduplikasi cache, dan deteksi siklus lolos uji.
   - [ ] `valgrind` nol leak di semua path error dan sukses.
   - Commit: `feat(module): add .zvk file imports with caching and cycle detection` | Tag: `v0.8.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.8.0` sesuai manifest file di `ROADMAP.md`. Tulis utuh `module.{h,c}`, integrasi `AST_IMPORT`, contoh modul, dan test siklus.

---

### `v0.8.1`: File I/O Lokal Terbatas (`fs_read`, `fs_write`, `fs_append`, `fs_exists`)

1. **Identitas Versi:** `v0.8.1` | Fase 6 | `[Done]` | Dependensi: `v0.8.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan skrip `.zvk` membaca dan menulis file lokal secara aman dengan batas ukuran dan error kategori `IO`.
   - In Scope: `fs_read(path)`, `fs_write(path, content)`, `fs_append(path, content)`, `fs_exists(path)`.
   - Out of Scope: operasi direktori rekursif, symlink traversal, permission chmod.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.8.1` | 20 |
   | `include/builtins_fs.h` | Baru | Deklarasi `builtin_fs_call()` | 25 |
   | `src/builtins_fs.c` | Baru | Implementasi 4 fungsi `fs_*` dengan batas ukuran 16 MiB dan penutupan `FILE*` rapi | 190 |
   | `src/builtins_std.c` | Ubah | Dispatch `fs_*` (atau route dari `eval.c`) | 120 |
   | `tests/test_fs.c` | Baru | Uji tulis/baca/append/exists, path tak ada, cleanup file sementara | 150 |

4. **Spesifikasi Teknis Mendalam:**
   - `fs_read(path)` mengembalikan `string`; gagal buka atau > 16 MiB menghasilkan `DIAG_IO`.
   - `fs_write(path, content)` dan `fs_append(path, content)` mengembalikan `bool` (`true` jika seluruh byte tertulis dan `fclose` sukses).
   - Edge case wajib: path kosong ditolak (`DIAG_IO`); kegagalan disk/permission menutup `FILE*` tanpa leak; dapat ditangkap dengan `try`/`catch`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   fs_write("/tmp/zvk_demo.txt", "halo file\n");
   println("exists:", fs_exists("/tmp/zvk_demo.txt"));
   print(fs_read("/tmp/zvk_demo.txt"));
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/fs.zvk
     exists: true
     halo file
     (exit code: 0)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_fs
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 4 fungsi `fs_*` lolos uji termasuk error path tidak ada.
   - [ ] File descriptor selalu ditutup di setiap jalur return.
   - Commit: `feat(fs): add local file I/O built-ins with size bounds` | Tag: `v0.8.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.8.1` sesuai manifest file di `ROADMAP.md`. Pastikan error `fs_*` dapat ditangkap oleh `try`/`catch`.

---

### `v0.8.2`: `struct`, Inisialisasi Field & Method Ringan

1. **Identitas Versi:** `v0.8.2` | Fase 6 | `[Done]` | Dependensi: `v0.8.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menambahkan tipe data terstruktur `struct` dengan field bertipe, akses titik (`obj.field`), dan method ringan (`self`) tanpa kompleksitas penuh pewarisan OOP.
   - In Scope: `struct Nama { field: tipe; fn method(self, ...) { ... } }`, literal inisialisasi `Nama { field: expr }`, akses & mutasi field, pemanggilan method `obj.method(...)`.
   - Out of Scope: inheritance, interface, polymorphism, visibility private/protected.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.8.2` | 20 |
   | `include/struct_val.h` | Baru | `ZStructDef`, `ZInstance`, tabel definisi struct | 60 |
   | `src/struct_val.c` | Baru | Konstruksi instance, cek tipe field, lookup field & method | 220 |
   | `src/parser_struct.c` | Baru | Parsing deklarasi `struct`, literal inisialisasi, akses `.` | 210 |
   | `src/eval_struct.c` | Baru | Evaluasi konstruksi, field get/set, method call dengan binding `self` | 220 |
   | `tests/test_struct.c` | Baru | Uji field missing, tipe field salah, method mutate `self`, nested struct | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF:
     ```ebnf
     struct_decl = "struct" IDENT "{" { field_decl | fn_decl } "}" ;
     field_decl  = IDENT ":" IDENT ";" ;
     struct_lit  = IDENT "{" [ IDENT ":" expr { "," IDENT ":" expr } ] "}" ;
     member_expr = postfix "." IDENT ;
     ```
   - Kepemilikan memori: `ZInstance` menyimpan `ZMap` field yang dimiliki instance tersebut; saat `value_free()`, semua field ikut dibebaskan.
   - Edge case wajib: field wajib tidak diisi saat inisialisasi -> `TYPE`; akses field yang tidak ada -> `RUNTIME`; duplikat nama field -> `SYNTAX`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/struct_val.h, src/struct_val.c, src/parser_struct.c`, `Bagian 2/2: src/eval_struct.c, include/version.h, tests/test_struct.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   struct User {
     name: string;
     age: int;
     fn label(self) -> string { return self.name + " (" + to_string(self.age) + ")"; }
   }
   let u = User { name: "Akmal", age: 21 };
   println(u.label());
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/struct.zvk
     Akmal (21)
     (exit code: 0)
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_struct
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Deklarasi, inisialisasi, get/set field, method `self`, dan nested struct lolos uji.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(struct): add lightweight structs, field checks, and self methods` | Tag: `v0.8.2`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.8.2` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 2 batch utuh tanpa placeholder.

---

### `v0.9.0`: Parser & Serializer JSON Murni C11

1. **Identitas Versi:** `v0.9.0` | Fase 6 | `[Done]` | Dependensi: `v0.8.2`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengganti pendekatan raw slice dari prototype HTTP lama dengan engine JSON RFC 8259 murni C11 (`json_parse` dan `json_stringify`) yang terhubung langsung ke `ZValue` (`map`, `array`, `string`, `int`, `float`, `bool`, `null`).
   - In Scope: `include/json.h`, `src/json_parse.c`, `src/json_write.c`, escape lengkap (`\"`, `\\`, `\b`, `\f`, `\n`, `\r`, `\t`), built-in `json_parse(s)` dan `json_stringify(v)`.
   - Out of Scope: JSON Schema validator, streaming parser multi-GB.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.9.0` | 20 |
   | `include/json.h` | Baru | API `json_parse()` dan `json_stringify()` | 35 |
   | `src/json_parse.c` | Baru | Recursive-descent parser JSON (`MAX_JSON_DEPTH = 64`) | 260 |
   | `src/json_write.c` | Baru | Serializer JSON dengan buffer dinamis dan escaping aman | 210 |
   | `tests/test_json.c` | Baru | Round-trip test, trailing comma ditolak, control char escaped, max depth | 190 |

4. **Spesifikasi Teknis Mendalam:**
   - `int json_parse(const char *src, size_t len, ZValue *out, Diagnostic *err);`.
   - `int json_stringify(const ZValue *val, char **out_str, size_t *out_len, Diagnostic *err);`.
   - Kepemilikan memori: `json_parse` mengalokasikan `ZValue` milik caller; `json_stringify` mengalokasikan `*out_str` yang wajib di-`free()` oleh caller.
   - Edge case wajib: JSON dengan trailing comma (`[1,]`), unquoted key, atau trailing garbage (`{} extra`) ditolak sebagai `SYNTAX`; escape karakter kontrol `< 0x20` menjadi `\u00xx`; kedalaman > 64 ditolak tanpa stack overflow.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/json.h, src/json_parse.c`, `Bagian 2/2: src/json_write.c, include/version.h, tests/test_json.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let obj = json_parse("{\"ok\":true,\"items\":[1,2]}");
   println(obj["ok"], json_stringify(obj));
   ```
   - Transkrip:
     ```text
     $ ./build/zevqir run examples/json.zvk
     true {"items":[1,2],"ok":true}
     (exit code: 0)
     ```
   - Error:
     ```text
     [ERR] 1:12: [SYNTAX] unexpected trailing comma in JSON array
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_json
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Round-trip JSON valid lulus dan JSON invalid ditolak dengan posisi error.
   - [ ] Escaping control char dan max-depth guard teruji.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(json): add pure C11 JSON parser and serializer with escaping` | Tag: `v0.9.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.9.0` sesuai manifest file di `ROADMAP.md`. Pisahkan `json_parse.c` dan `json_write.c`, patuhi batas `<= 300 LOC`, dan uji round-trip + invalid JSON.

---

### `v0.9.1`: Audit Manajemen Memori & Uji ASan/UBSan + Valgrind Menyeluruh

1. **Identitas Versi:** `v0.9.1` | Fase 6 | `[Done]` | Dependensi: `v0.9.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memastikan seluruh subsystem Fase 0 sampai Fase 6 bebas memory leak, use-after-free, signed overflow, dan undefined behavior sebelum mengunci `v1.0.0`.
   - In Scope: `include/arena.h`, `src/arena.c` (arena allocator opsional untuk alokasi sementara AST/scratch), audit cleanup di `src/main.c` dan `src/repl.c`, script `tests/run_all_sanitizers.sh`.
   - Out of Scope: fitur sintaks baru, HTTP server.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `0.9.1` | 20 |
   | `include/arena.h` | Baru | Struct `Arena` dan API `arena_init`/`arena_alloc`/`arena_reset`/`arena_free` | 45 |
   | `src/arena.c` | Baru | Bump-pointer arena berbasis chained blocks (alignment 8 byte) | 150 |
   | `tests/test_arena.c` | Baru | Uji alignment, reset, alokasi besar melebihi block size | 120 |
   | `tests/run_all_sanitizers.sh` | Baru | Jalankan seluruh binary test di bawah ASan/UBSan + Valgrind | 60 |

4. **Spesifikasi Teknis Mendalam:**
   - `void *arena_alloc(Arena *a, size_t size);` wajib mengembalikan pointer aligned ke `max_align_t` atau 8 byte; jika `size` melebihi `block_cap`, buat blok khusus sebesar `size`.
   - Edge case wajib: `arena_reset()` mempertahankan blok pertama agar reuse tidak memicu `malloc` berulang; `arena_alloc(a, 0)` mengembalikan `NULL` aman atau blok minimal yang terdokumentasi.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile` (`test_arena`, target `audit`).
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ bash tests/run_all_sanitizers.sh
   [OK] ASan/UBSan: all tests passed (0 errors)
   [OK] Valgrind: all tests passed (0 bytes leaked)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/run_all_sanitizers.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Seluruh binary test lolos `-fsanitize=address,undefined` tanpa laporan.
   - [ ] Seluruh binary test lolos `valgrind --leak-check=full --error-exitcode=1`.
   - Commit: `perf(mem): add arena allocator and full ASan/UBSan/Valgrind audit` | Tag: `v0.9.1`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v0.9.1` sesuai manifest file di `ROADMAP.md`. Tulis utuh `arena.{h,c}`, `tests/test_arena.c`, `tests/run_all_sanitizers.sh`, dan `Makefile`.

---

## Fase 7: Rilis Stabil Bahasa Inti Terminal (`v1.0.0`)

### `v1.0.0`: Grammar EBNF Terkunci, Suite Regresi E2E & Referensi Bahasa

1. **Identitas Versi:** `v1.0.0` | Fase 7 | `[Done]` | Dependensi: `v0.9.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengunci spesifikasi bahasa inti Zevqir untuk penggunaan terminal dan REPL (`v1.0`), lengkap dengan suite regresi end-to-end, benchmark awal di WSL2, dan dokumentasi referensi.
   - In Scope: `docs/LANGUAGE_SPEC.md` (EBNF lengkap), `docs/BENCHMARKS.md` (hasil nyata WSL2 Debian 13, bukan angka tebakan), `tests/test_e2e_v1.sh`, `examples/calculator_cli.zvk` (program terminal lengkap memakai input, `switch`, loop, fungsi, `try`/`catch`), pembaruan `README.md` dan `CHANGELOG.md`.
   - Out of Scope: networking, socket TCP, HTTP server (mulai di `v1.1.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.0.0` | 20 |
   | `docs/LANGUAGE_SPEC.md` | Baru | Grammar EBNF terkunci, aturan tipe, operator, error code | 260 |
   | `docs/BENCHMARKS.md` | Baru | Perintah benchmark & tabel tempat hasil nyata WSL2 | 80 |
   | `examples/calculator_cli.zvk` | Baru | Aplikasi kalkulator interaktif memakai `while`, `switch`, `read*`, `try`/`catch` | 60 |
   | `tests/test_e2e_v1.sh` | Baru | Menjalankan seluruh skenario CLI, REPL, file I/O, JSON, modul | 120 |
   | `README.md` | Baru | Panduan instalasi, quickstart terminal & REPL, ringkasan fitur `v1.0.0` | 140 |
   | `CHANGELOG.md` | Baru | Ringkasan perubahan `v0.1.0` sampai `v1.0.0` | 100 |

4. **Spesifikasi Teknis Mendalam:**
   - Kompatibilitas mundur: seluruh grammar di `docs/LANGUAGE_SPEC.md` dikunci untuk seri `1.x`.
   - Tidak ada fitur baru pada compiler/runtime di versi ini; hanya perbaikan bug yang ditemukan saat regresi E2E (jika ada, dicatat eksplisit).
   - Edge case wajib: setiap angka benchmark di `docs/BENCHMARKS.md` wajib berasal dari eksekusi nyata di mesin WSL2 Debian 13 (tidak boleh diisi angka fiktif).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 7 file manifest utuh, 100% ASCII di output terminal.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --version
   Zevqir v1.0.0
   $ printf "10\n+\n5\nq\n" | ./build/zevqir run examples/calculator_cli.zvk
   Hasil: 15.0
   Selesai.
   (exit code: 0)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_e2e_v1.sh
   bash tests/run_all_sanitizers.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua test unit, E2E, ASan/UBSan, dan Valgrind lolos 100%.
   - [ ] `docs/LANGUAGE_SPEC.md`, `README.md`, `CHANGELOG.md` selaras dengan perilaku aktual binary `v1.0.0`.
   - [ ] Belum ada kode networking/HTTP di build `v1.0.0`.
   - Commit: `release: Zevqir v1.0.0 core terminal language` | Tag: `v1.0.0`.
9. **Handoff Prompt:**
   > Finalisasi Zevqir `v1.0.0` sesuai manifest file di `ROADMAP.md`. Tulis utuh `docs/LANGUAGE_SPEC.md`, `examples/calculator_cli.zvk`, `tests/test_e2e_v1.sh`, `README.md`, dan `CHANGELOG.md`. Jangan mengarang angka benchmark.

---

## Fase 8: Transisi ke Networking, HTTP Server & Runtime API (`v1.1.x` sampai `v1.5.x`)

Fase ini memigrasikan fitur dari arsip `legacy/http-v0.6.4` ke atas runtime bahasa Zevqir `v1.0.0`. Semua handler route wajib dieksekusi sebagai kode `.zvk` penuh (variabel, `if`/`else`, `switch`, fungsi, JSON), bukan response statis hardcoded di C.

### `v1.1.0`: Socket TCP POSIX & Parser Request HTTP/1.1 (`Content-Length` Penuh)

1. **Identitas Versi:** `v1.1.0` | Fase 8 | `[Done]` | Dependensi: `v1.0.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: membangun lapisan TCP socket POSIX dan parser HTTP/1.1 yang menggantikan `read()` tunggal 4096 byte dari prototype `v0.6.4` dengan pembacaan header + body penuh berbasis `Content-Length`.
   - In Scope: `include/http_parse.h`, `src/http_parse.c`, `include/http_sock.h`, `src/http_sock.c`, batas ukuran header (16 KiB) dan body (4 MiB), `SO_REUSEADDR`.
   - Out of Scope: routing `.zvk`, middleware, `/_debug`, TLS/HTTPS.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.1.0` | 20 |
   | `include/http_parse.h` | Baru | Struct `HttpRequest`, `HttpHeader`, fungsi `http_parse_request()` | 55 |
   | `src/http_parse.c` | Baru | Parse request line, headers (case-insensitive `Content-Length`), query slice, body | 250 |
   | `include/http_sock.h` | Baru | API `http_listen()`, `http_read_full_request()`, `http_write_all()` | 40 |
   | `src/http_sock.c` | Baru | Socket POSIX, read loop sampai `\r\n\r\n` + `Content-Length`, write loop | 220 |
   | `tests/test_http_parse.c` | Baru | Uji request GET/POST, body > 4 KiB, header korup, oversized body ditolak | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - `http_read_full_request()` membaca bertahap ke buffer dinamis sampai header selesai, mem-parse `Content-Length`, lalu membaca sisa body sampai lengkap atau mencapai timeout/limit 4 MiB.
   - `http_write_all()` menangani partial write dari `write()`.
   - Kepemilikan memori: `HttpRequest` dimiliki satu siklus koneksi dan dibebaskan penuh oleh `http_request_free()` sebelum `close(client_fd)`.
   - Edge case wajib: `Content-Length` negatif atau non-numerik -> `400 Bad Request`; request tanpa `\r\n\r\n` melebihi 16 KiB -> `400`/`431`; body > 4 MiB -> `413`; partial read/write ditangani loop.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/http_parse.h, include/http_sock.h, src/http_parse.c`, `Bagian 2/2: src/http_sock.c, include/version.h, tests/test_http_parse.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/test_http_parse
   [OK] GET /health?a=1 parsed
   [OK] POST /items with 8192B body parsed
   [OK] invalid Content-Length rejected (400)
   [OK] test_http_parse: 15 cases passed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_http_parse
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Body > 4096 byte terbaca utuh tanpa terpotong.
   - [ ] Header korup, `Content-Length` invalid, dan body oversized ditolak aman.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(http): add POSIX TCP layer and full Content-Length HTTP/1.1 parser` | Tag: `v1.1.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.1.0` sesuai manifest file di `ROADMAP.md`. Ganti kelemahan `read(4096)` dari `legacy/http-v0.6.4` dengan loop baca `Content-Length` penuh.

---

### `v1.2.0`: Integrasi Handler `.zvk` ke Router HTTP & Method

1. **Identitas Versi:** `v1.2.0` | Fase 8 | `[Done]` | Dependensi: `v1.1.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengaktifkan built-in server HTTP di bahasa `.zvk` (`http_route`, `http_serve`) sehingga handler setiap route adalah fungsi `.zvk` asli yang dapat menjalankan logika penuh.
   - In Scope: `include/http_server.h`, `src/http_server.c`, built-in `http_route(method, path, handler_name)`, `http_serve(port)`, dispatch `GET`/`POST`/`PUT`/`DELETE`/`PATCH`, objek `req` (`method`, `path`, `raw_body`) bertipe `ZMap`.
   - Out of Scope: parameter path `:id`, middleware, `/_debug`, graceful shutdown sinyal.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.2.0` | 20 |
   | `include/http_server.h` | Baru | Struct `RouteEntry`, `HttpServer` dan API `http_server_*` | 50 |
   | `src/http_server.c` | Baru | Tabel route dinamis, loop accept, invoke fungsi `.zvk`, kirim response | 260 |
   | `src/builtins_http.c` | Baru | Binding built-in `http_route` dan `http_serve` ke `EvalContext` | 150 |
   | `examples/api_v12.zvk` | Baru | API sederhana dengan logika `if`/`else` di dalam handler `.zvk` | 30 |
   | `tests/test_http_server.sh` | Baru | Start server background, `curl` GET/POST, verifikasi body, stop bersih | 70 |

4. **Spesifikasi Teknis Mendalam:**
   - Handler function `.zvk` memiliki signature `fn nama(req) -> map` atau mengembalikan `string`/`map` (otomatis diserialisasi lewat `json_stringify()` bila `map`).
   - Kepemilikan memori: `HttpServer` memiliki daftar string `method`, `path`, `handler_name`; `req` `ZMap` dibuat per request dan langsung dibebaskan setelah handler selesai.
   - Edge case wajib: method tidak cocok pada path yang ada -> `405` dengan header `Allow`; path tidak ditemukan -> `404`; error runtime di handler -> `500` tanpa mematikan server.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/http_server.h, src/http_server.c`, `Bagian 2/2: src/builtins_http.c, examples/api_v12.zvk, tests/test_http_server.sh, include/version.h, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   fn health(req) -> map {
     return {"ok": true, "engine": "Zevqir", "version": "1.2.0"};
   }
   http_route("GET", "/health", "health");
   http_serve(8080);
   ```
   - Transkrip:
     ```text
     $ curl -i http://localhost:8080/health
     HTTP/1.1 200 OK
     Content-Type: application/json
     Content-Length: 47
     Connection: close

     {"engine":"Zevqir","ok":true,"version":"1.2.0"}
     ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_http_server.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Handler `.zvk` dapat menggunakan variabel, `if`/`else`, `switch`, dan loop saat memproses request.
   - [ ] Error runtime di satu request menghasilkan `500` dan server tetap melayani request berikutnya.
   - Commit: `feat(http): connect HTTP router to real .zvk handler functions` | Tag: `v1.2.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.2.0` sesuai manifest file di `ROADMAP.md`. Pastikan handler benar-benar memanggil fungsi `.zvk`, bukan JSON statis hardcoded.

---

### `v1.3.0`: Parameter Path (`:id`), Query String, Status Code Kustom & Header

1. **Identitas Versi:** `v1.3.0` | Fase 8 | `[Done]` | Dependensi: `v1.2.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mendukung routing REST lengkap dengan parameter dinamis `:id`, parsing query string menjadi `ZMap`, custom status code (`201`, `204`, `400`, `401`, `403`, `404`, `405`, `500`), serta custom response headers dan `Allow` unik.
   - In Scope: `include/http_router.h`, `src/http_router.c`, pengayaan objek `req` (`params`, `query`) dan return `map` opsional (`status`, `headers`, `body`).
   - Out of Scope: regex route kompleks, wildcard multi-segment, middleware.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.3.0` | 20 |
   | `include/http_router.h` | Baru | API `http_route_match()` dan `http_parse_query()` | 40 |
   | `src/http_router.c` | Baru | Segment matcher (`:param`), URL-decode query string, header `Allow` deduplikasi | 230 |
   | `src/http_server.c` | Ubah | Gunakan `http_router` dan dukung return map `{status, headers, body}` | 290 |
   | `tests/test_http_router.c` | Baru | Uji `/users/:id`, query `?page=2&q=a+b`, duplicate `Allow`, URL-decode `%20` | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - Route `/users/:id` cocok dengan `/users/42` (`req["params"]["id"] == "42"`), tidak cocok dengan `/users/42/posts` atau `/users/`.
   - Jika handler mengembalikan map dengan key `"status"` (`int`) dan `"body"`, kirim status code tersebut; bila `"body"` tidak ada, serialisasi seluruh map sebagai `200 OK`.
   - Edge case wajib: query string tanpa `=` (`?flag`) bernilai `""`; `%` invalid (`%ZZ`) di URL-decode ditolak `400`; CRLF injection (`\r` atau `\n`) di nilai header kustom ditolak `500`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ curl -i "http://localhost:8080/users/42?role=dev"
   HTTP/1.1 200 OK
   Content-Type: application/json

   {"id":"42","role":"dev"}
   ```
   - Method salah:
   ```text
   $ curl -i -X DELETE http://localhost:8080/health
   HTTP/1.1 405 Method Not Allowed
   Allow: GET
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_http_router
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Param `:id`, query string URL-decode, status kustom, dan proteksi CRLF header lolos uji.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(http): add path params, query parser, custom status and headers` | Tag: `v1.3.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.3.0` sesuai manifest file di `ROADMAP.md`. Sertakan proteksi CRLF injection pada header response dan deduplikasi `Allow`.

---

### `v1.4.0`: Middleware Pipeline, Logging ASCII & Endpoint `/_debug`

1. **Identitas Versi:** `v1.4.0` | Fase 8 | `[Partial]` | Dependensi: `v1.3.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memindahkan fitur logging ASCII dan `/_debug` dari `legacy/http-v0.6.4` dengan mekanisme keamanan eksplisit (aktif hanya saat flag `--debug`), serta menambahkan hook middleware `before`/`after`.
   - In Scope: `include/http_log.h`, `src/http_log.c`, built-in `http_use_before(fn)` / `http_use_after(fn)`, endpoint `/_debug` hanya aktif bila `--debug` diberikan di CLI.
   - Out of Scope: distributed tracing, external log shipper.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.4.0` | 20 |
   | `include/http_log.h` | Baru | Format log ASCII seragam `[OK]`/`[WARN]`/`[ERR]` + handler `/_debug` | 35 |
   | `src/http_log.c` | Baru | Logging durasi ms (`clock_gettime`), status, method, path; endpoint `/_debug` | 150 |
   | `src/http_server.c` | Ubah | Eksekusi middleware `before`/`after` dan guard `--debug` | 295 |
   | `tests/test_http_mw.sh` | Baru | Uji middleware short-circuit `401`, `/_debug` mati tanpa flag, aktif dengan `--debug` | 80 |

4. **Spesifikasi Teknis Mendalam:**
   - Middleware `before(req)`: bila mengembalikan map non-kosong dengan `"status"`, request langsung dihentikan dan response dikirim (cocok untuk auth/rate-limit).
   - Format log ASCII: `[OK] GET /health -> 200 (0.4ms)`, `[WARN] POST /health -> 405 (0.1ms)`, `[ERR] GET /boom -> 500 (1.2ms)`.
   - Edge case wajib: tanpa flag `--debug`, `GET /_debug` mengembalikan `404 Not Found` (tidak membocorkan metadata server).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir run examples/api_v12.zvk --debug
   [OK] Zevqir v1.4.0 listening on http://localhost:8080 (debug=on)
   [OK] GET /health -> 200 (0.3ms)
   [WARN] POST /health -> 405 (0.1ms)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_http_mw.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Middleware `before` bisa short-circuit request.
   - [ ] `/_debug` tertutup (`404`) secara default dan terbuka (`200`) hanya dengan `--debug`.
   - [ ] Seluruh log ASCII murni tanpa emoji.
   - Commit: `feat(http): add middleware hooks, ASCII request logger, and gated /_debug` | Tag: `v1.4.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.4.0` sesuai manifest file di `ROADMAP.md`. Pastikan `/_debug` mati secara default tanpa `--debug`.

---

### `v1.5.0`: Body JSON Terintegrasi, `json_escape` & Graceful Shutdown

1. **Identitas Versi:** `v1.5.0` | Fase 8 | `[Done]` | Dependensi: `v1.4.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menghubungkan JSON engine `v0.9.0` langsung ke body request/response HTTP dan menambahkan penanganan sinyal `SIGINT`/`SIGTERM` untuk penutupan socket bersih tanpa leak.
   - In Scope: auto-parse `req["json"]` bila `Content-Type: application/json`, serialisasi aman dengan `json_stringify()`, signal handler `SIGINT`/`SIGTERM` (`sig_atomic_t`), cleanup penuh `HttpServer` + `ModuleCache` + `EvalContext` saat shutdown.
   - Out of Scope: HTTPS/TLS, HTTP/2, WebSocket.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.5.0` | 20 |
   | `include/http_signal.h` | Baru | `volatile sig_atomic_t g_stop` dan `http_install_signals()` | 30 |
   | `src/http_signal.c` | Baru | Registrasi `sigaction` (`SIGINT`, `SIGTERM`, `SIGPIPE` ignore) | 60 |
   | `src/http_server.c` | Ubah | Auto-parse JSON body (`400` bila invalid), cek `g_stop`, cleanup penuh | 295 |
   | `tests/test_http_shutdown.sh` | Baru | Kirim JSON valid/invalid, lalu `kill -TERM` dan cek valgrind 0 leak | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - `SIGPIPE` diabaikan agar client yang memutus koneksi di tengah response tidak membunuh server.
   - Saat `SIGINT`/`SIGTERM` diterima, `g_stop = 1`, loop `accept()` keluar rapi (tanpa `SA_RESTART`), listening socket ditutup, dan seluruh struktur memori dibebaskan.
   - Edge case wajib: `Content-Type: application/json` dengan body JSON rusak mengembalikan `400 Bad Request` (`{"error":"invalid JSON body","ok":false}`) sebelum masuk handler.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ curl -s -X POST -H "Content-Type: application/json" -d '{bad}' http://localhost:8080/users
   {"error":"invalid JSON body","ok":false}
   $ kill -TERM $PID
   [OK] Shutdown signal received, closing server cleanly.
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_http_shutdown.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Body JSON valid ter-parse ke `req["json"]`; invalid ditolak `400`.
   - [ ] `SIGINT`/`SIGTERM` menutup server dengan Valgrind 0 byte leaked.
   - Commit: `feat(http): integrate JSON bodies and graceful SIGINT/SIGTERM shutdown` | Tag: `v1.5.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.5.0` sesuai manifest file di `ROADMAP.md`. Gunakan `sigaction` tanpa `SA_RESTART` dan verifikasi shutdown dengan Valgrind.

---

## Fase 9: Tooling, Test Runner, Performa Runtime & Rilis Ekosistem (`v1.6.x` sampai `v2.0.0`)

### `v1.6.0`: Konfigurasi Environment (`.env` & `env_get`)

1. **Identitas Versi:** `v1.6.0` | Fase 9 | `[Done]` | Dependensi: `v1.5.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mendukung konfigurasi port, host, dan mode server lewat file `.env` dan environment variable OS tanpa hardcoded secret di `.zvk`.
   - In Scope: `include/dotenv.h`, `src/dotenv.c`, built-in `env_load(path)` dan `env_get(key, default_val)`.
   - Out of Scope: YAML/TOML parser, vault secret manager.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.6.0` | 20 |
   | `include/dotenv.h` | Baru | API `dotenv_load()` dan `dotenv_get()` | 30 |
   | `src/dotenv.c` | Baru | Parser baris `KEY=VALUE`, komentar `#`, trim kutip, fallback `getenv()` | 180 |
   | `src/builtins_std.c` | Ubah | Dispatch `env_load` dan `env_get` | 150 |
   | `tests/test_dotenv.c` | Baru | Uji override priority (OS env > `.env`), nilai berkutip, baris kosong/komentar | 130 |

4. **Spesifikasi Teknis Mendalam:**
   - Prioritas lookup: environment variable OS (`getenv`) lebih tinggi daripada nilai dari file `.env` agar deployment bisa meng-override tanpa mengedit file.
   - Edge case wajib: nilai dengan `=` di dalamnya (`DB_URL=a=b`) dipotong hanya di `=` pertama; key kosong ditolak (`DIAG_IO`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 5 file manifest + pembaruan `Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   env_load(".env");
   let port: int = to_int(env_get("PORT", "8080"));
   println("port =", port);
   ```
   ```text
   $ PORT=9090 ./build/zevqir run examples/env.zvk
   port = 9090
   (exit code: 0)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_dotenv
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] OS env meng-override `.env` dengan benar.
   - [ ] `valgrind` nol leak.
   - Commit: `feat(config): add .env loader and env_get built-in` | Tag: `v1.6.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.6.0` sesuai manifest file di `ROADMAP.md`. Pastikan `=` di dalam value tetap utuh dan OS env memiliki prioritas lebih tinggi.

---

### `v1.7.0`: Test Runner Bawaan (`zevqir test`), `check` & `fmt` Dasar

1. **Identitas Versi:** `v1.7.0` | Fase 9 | `[Done]` | Dependensi: `v1.6.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memudahkan pengujian dan pemeriksaan kualitas kode `.zvk` langsung lewat CLI tanpa skrip eksternal.
   - In Scope: built-in `assert(cond, msg)`, subcommand `zevqir check <file.zvk>` (parse + validasi tanpa eksekusi), `zevqir test <file.zvk>` (menjalankan semua fungsi berawalan `test_`), `zevqir fmt <file.zvk>` (indentasi blok 2 spasi dari AST/token).
   - Out of Scope: coverage report HTML, watch mode, LSP server penuh.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.7.0` | 20 |
   | `include/fmt.h` | Baru | API `fmt_source()` | 25 |
   | `src/fmt.c` | Baru | Formatter berbasis token dengan indentasi 2 spasi | 240 |
   | `src/test_runner.c` | Baru | Runner otomatis untuk fungsi `test_*` dan ringkasan `[OK]`/`[ERR]` | 180 |
   | `src/cli.c` | Ubah | Subcommand `check`, `test`, `fmt` | 190 |
   | `tests/sample_suite.zvk` | Baru | Contoh suite test `.zvk` lulus dan gagal | 30 |

4. **Spesifikasi Teknis Mendalam:**
   - `zevqir test` menangkap `CTRL_THROW` pada tiap fungsi `test_*`, melaporkan jumlah lulus/gagal, dan mengembalikan exit code `0` hanya jika semua lulus (`1` bila ada yang gagal).
   - `zevqir fmt` tidak mengubah semantik program; hanya mencetak hasil format ke `stdout` (atau `--write` opsional).
   - Edge case wajib: file tanpa fungsi `test_*` melaporkan `[WARN] no test_* functions found` dan exit `0`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/fmt.h, src/fmt.c, src/test_runner.c`, `Bagian 2/2: src/cli.c, include/version.h, tests/sample_suite.zvk, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir test tests/sample_suite.zvk
   [OK]   test_math_add
   [OK]   test_switch_branch
   Summary: 2 passed, 0 failed
   (exit code: 0)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   ./build/zevqir check examples/api_v12.zvk
   ./build/zevqir test tests/sample_suite.zvk
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `check`, `test`, dan `fmt` bekerja dan mengembalikan exit code akurat.
   - [ ] Semua file sumber `<= 300 LOC`.
   - Commit: `feat(cli): add zevqir check, test runner, and basic formatter` | Tag: `v1.7.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.7.0` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 2 batch utuh tanpa placeholder.

---

### `v1.8.0`: Non-Blocking I/O Loop (`epoll`) & Worker Konkurensi Terbatas

1. **Identitas Versi:** `v1.8.0` | Fase 9 | `[Partial]` | Dependensi: `v1.7.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: meningkatkan throughput HTTP server dari blocking `accept()` tunggal ke I/O multiplexing `epoll()` Linux dengan batas koneksi dan timeout idle agar satu klien lambat tidak memblokir klien lain.
   - In Scope: `include/http_loop.h`, `src/http_loop.c`, `epoll_create1`/`epoll_ctl`/`epoll_wait`, `O_NONBLOCK`, idle timeout 5 detik, batas koneksi simultan (default 256).
   - Out of Scope: async/await di level sintaks `.zvk`, cluster multi-host.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.8.0` | 20 |
   | `include/http_loop.h` | Baru | Struct `ConnState`, `EventLoop`, API `loop_*` | 60 |
   | `src/http_loop.c` | Baru | State machine read/write non-blocking berbasis `epoll`, timeout sweep | 290 |
   | `src/http_server.c` | Ubah | Gunakan `EventLoop` alih-alih blocking loop | 280 |
   | `tests/test_http_concurrent.sh` | Baru | Uji klien lambat + 20 request paralel dengan `curl` | 80 |

4. **Spesifikasi Teknis Mendalam:**
   - Setiap `ConnState` memiliki buffer baca/tulis terpisah dan timestamp aktivitas terakhir.
   - Bila koneksi idle > 5 detik atau buffer melebihi batas, tutup fd dan bebaskan `ConnState`.
   - Edge case wajib: `EAGAIN`/`EWOULDBLOCK` tidak dianggap error fatal; saat `g_stop = 1`, seluruh `ConnState` aktif ditutup bersih sebelum `epoll_fd` ditutup.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/http_loop.h, src/http_loop.c`, `Bagian 2/2: src/http_server.c, include/version.h, tests/test_http_concurrent.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ bash tests/test_http_concurrent.sh
   [OK] slow client did not block 20 concurrent requests
   [OK] idle connection closed after timeout
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_http_concurrent.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] 20 request paralel sukses sementara 1 koneksi lambat terbuka.
   - [ ] Tidak ada leak fd atau memori saat shutdown dengan koneksi masih terbuka.
   - Commit: `perf(http): replace blocking accept loop with Linux epoll event loop` | Tag: `v1.8.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.8.0` sesuai manifest file di `ROADMAP.md`. Pastikan `epoll` non-blocking menutup semua `ConnState` dan fd saat shutdown.

---

### `v1.9.0`: Compiler & Bytecode VM Stack-Based (`.zbc`)

1. **Identitas Versi:** `v1.9.0` | Fase 9 | `[Partial]` | Dependensi: `v1.8.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: merancang ulang `vm/` dari nol (menggantikan prototipe stale di `legacy/http-v0.6.4`) untuk mengkompilasi AST inti menjadi bytecode stack-based dan membandingkan performa terhadap tree-walk evaluator.
   - In Scope: `include/bytecode.h`, `src/bc_compiler.c`, `include/vm.h`, `src/vm.c`, serialisasi file `.zbc` dengan magic header + versi, flag `--vm` untuk menjalankan melalui VM.
   - Out of Scope: JIT compiler, AOT transpile ke C11, computed goto (opsional pasca-v2.0).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `1.9.0` | 20 |
   | `include/bytecode.h` | Baru | Enum `OpCode`, struct `BcChunk`, `BcHeader` | 75 |
   | `src/bc_compiler.c` | Baru | Kompilasi ekspresi, variabel lokal, `if`, loop, call ke bytecode | 280 |
   | `include/vm.h` | Baru | Struct `VmState` (value stack, call frames) dan API `vm_exec()` | 45 |
   | `src/vm.c` | Baru | Dispatch loop `switch` C11 standar (strict `-pedantic`), stack guard | 270 |
   | `tests/test_vm_parity.sh` | Baru | Pastikan hasil eksekusi `--vm` identik 100% dengan tree-walk pada suite inti | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - Header `.zbc`: magic 4 byte `"ZVBC"`, versi bytecode `uint16_t`, jumlah konstanta, panjang kode. File `.zbc` dengan magic/versi salah ditolak aman.
   - Edge case wajib: stack underflow/overflow di VM mengembalikan `DIAG_RUNTIME` tanpa memory corruption; validasi jump offset sebelum eksekusi `.zbc`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Bagi 2 batch: `Bagian 1/2: include/bytecode.h, include/vm.h, src/bc_compiler.c`, `Bagian 2/2: src/vm.c, include/version.h, tests/test_vm_parity.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ bash tests/test_vm_parity.sh
   [OK] tree-walk == vm on 12 core programs (exact stdout & exit code match)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_vm_parity.sh
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/zevqir run examples/loops.zvk --vm
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Output dan exit code `--vm` identik dengan tree-walk evaluator.
   - [ ] Tidak memakai ekstensi non-standar sehingga tetap lolos `-std=c11 -pedantic`.
   - Commit: `feat(vm): add stack-based bytecode compiler, .zbc format, and VM parity suite` | Tag: `v1.9.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v1.9.0` sesuai manifest file di `ROADMAP.md`. Tetap patuhi `-std=c11 -pedantic` (tanpa computed goto) dan sertakan test parity.

---

### `v2.0.0`: Hardening Keamanan HTTP/Parser & Rilis Stabil Bahasa Umum + Runtime Backend

1. **Identitas Versi:** `v2.0.0` | Fase 9 | `[Done]` | Dependensi: `v1.9.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengaudit keamanan seluruh parser (`.zvk`, JSON, HTTP) dan merilis Zevqir `v2.0.0` sebagai bahasa pemrograman terminal/interaktif sekaligus runtime backend yang terverifikasi end-to-end di WSL2 Debian 13.
   - In Scope: corpus fuzz/negative input (`tests/fuzz_inputs/`), batas resource lengkap (nesting depth, header count, body size, file size, max steps), dokumentasi `docs/SECURITY.md` dan pembaruan `README.md` / `CHANGELOG.md` / `docs/LANGUAGE_SPEC.md`, soak test HTTP.
   - Out of Scope: klaim audit eksternal/sertifikasi, package registry publik, TLS native tanpa keputusan library.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.0.0` | 20 |
   | `docs/SECURITY.md` | Baru | Daftar batas resource, threat model dasar, penanganan error parser/HTTP | 120 |
   | `tests/test_negative_corpus.sh` | Baru | Uji input rusak pada lexer, parser, JSON, HTTP, `.env`, dan `.zbc` | 110 |
   | `tests/test_soak_v2.sh` | Baru | 500 request beruntun + shutdown bersih di bawah ASan/UBSan | 80 |
   | `README.md` | Ubah | Panduan lengkap CLI, REPL, bahasa inti, dan HTTP API `v2.0.0` | 200 |
   | `CHANGELOG.md` | Ubah | Catatan rilis `v1.1.0` sampai `v2.0.0` | 150 |
   | `docs/LANGUAGE_SPEC.md` | Ubah | Sinkronisasi API `http_*`, `env_*`, dan format `.zbc` | 280 |

4. **Spesifikasi Teknis Mendalam:**
   - Seluruh batas defensif terverifikasi: `MAX_PARSE_DEPTH`, `MAX_CALL_DEPTH`, `MAX_JSON_DEPTH`, batas file 16 MiB, batas header HTTP 16 KiB, batas body HTTP 4 MiB, batas koneksi `epoll` 256, validasi magic/offset `.zbc`.
   - Tidak ada perubahan breaking yang tidak tercatat di `CHANGELOG.md`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 7 file manifest utuh, semua angka performa/test berasal dari eksekusi nyata di WSL2 Debian 13.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --version
   Zevqir v2.0.0
   $ bash tests/test_negative_corpus.sh
   [OK] negative corpus: 0 crashes, 0 sanitizer errors
   $ bash tests/test_soak_v2.sh
   [OK] soak test: 500/500 requests succeeded, clean shutdown
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang
   make clean && make && make test
   bash tests/test_e2e_v1.sh
   bash tests/test_negative_corpus.sh
   bash tests/test_soak_v2.sh
   bash tests/run_all_sanitizers.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Corpus input rusak menghasilkan error terkontrol tanpa crash/UB.
   - [ ] Soak test 500 request lulus dengan ASan/UBSan dan Valgrind 0 leak.
   - [ ] Seluruh dokumentasi (`README.md`, `CHANGELOG.md`, `docs/LANGUAGE_SPEC.md`, `docs/SECURITY.md`) sinkron dengan binary `v2.0.0`.
   - Commit: `release: Zevqir v2.0.0 core language and HTTP runtime` | Tag: `v2.0.0`.
9. **Handoff Prompt:**
   > Finalisasi Zevqir `v2.0.0` sesuai manifest file di `ROADMAP.md`. Tulis utuh semua dokumentasi dan script verifikasi keamanan/soak test; jangan mengarang hasil pengukuran yang belum dijalankan.

---

## Prinsip Penomoran Versi (SemVer)

- **MAJOR (`X.0.0`)**: milestone arsitektur utama (`v1.0.0` stabil bahasa inti terminal, `v2.0.0` stabil bahasa umum + runtime backend).
- **MINOR (`0.X.0` / `1.X.0`)**: penambahan modul atau kemampuan bahasa baru yang kompatibel dengan seri sebelumnya.
- **PATCH (`X.Y.Z`)**: perluasan granular dalam fase yang sama, perbaikan bug, keamanan memori, dan audit tanpa mematahkan fitur yang sudah ada.
