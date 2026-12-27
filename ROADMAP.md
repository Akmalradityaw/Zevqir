# Roadmap Pengembangan Zevqir (`v0.1.0` sampai `v5.0.0`)

**Zevqir** (ekstensi resmi `.zvk`) adalah bahasa pemrograman yang dibangun dari nol dengan **C11** di WSL2 Debian 13 (monorepo `~/my-lang`), tanpa dependensi pihak ketiga untuk runtime inti.

Arah utama roadmap ini: pengguna harus bisa menulis file `.zvk`, menjalankannya dari terminal (`zevqir run <file.zvk>`), menerima input interaktif dari `stdin`, memakai tipe data, `if`/`else`, `switch`, dan perulangan, serta bekerja di REPL **jauh sebelum** menyentuh socket TCP atau HTTP API.

---

## Alur Progresi Arsitektur

```mermaid
flowchart TD
  F0["Fase 0 (v0.1.x): CLI, Build C11 Ketat, Diagnostik ASCII"] --> F1["Fase 1 (v0.2.x): Lexer line:col, Parser Recursive-Descent, AST"]
  F1 --> F2["Fase 2 (v0.3.x): Tipe Data, Scope, Operator, Evaluator"]
  F2 --> F3["Fase 3 (v0.4.x): print/println, Input stdin, REPL"]
  F3 --> F4["Fase 4 (v0.5.x): if/else, ternary, switch, Loops"]
  F4 --> F5["Fase 5 (v0.6-0.7): Fungsi, Koleksi, Stdlib, try/catch"]
  F5 --> F6["Fase 6 (v0.8-0.9): Import, File I/O, Struct, JSON C11"]
  F6 --> F7["Fase 7 (v1.0.0): Rilis Stabil Bahasa Inti Terminal"]
  F7 --> F8["Fase 8 (v1.1-1.5): HTTP/1.1 Server, Route .zvk, /_debug"]
  F8 --> F9["Fase 9 (v1.6-2.0): .env, Test Runner, VM Subset, v2.0.0"]
  F9 --> F10["Fase 10-11 (v2.1-3.0): Middleware, epoll/WSAPoll, .zbc, Pkg, LSP v2, v3.0.0"]
  F10 --> F12["Fase 12-13 (v3.1-4.0): ZFrame GUI (Win32, GTK3, Headless)"]
  F12 --> F14["Fase 14-15 (v4.1-5.0): DAP, Extensions, WS/TLS, FFI, Bundler, v5.0.0"]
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
| `v1.4.0` | Fase 8 | Middleware & Debug | Middleware `before`/`after`, log request ASCII, endpoint `/_debug` | 6 | `[Done]` |
| `v1.5.0` | Fase 8 | JSON API & Shutdown | Body JSON terintegrasi, `json_escape`, `SIGINT`/`SIGTERM` graceful shutdown | 6 | `[Done]` |
| `v1.6.0` | Fase 9 | Config & `.env` | Parser `.env`, `env_get`, mode dev/prod | 5 | `[Done]` |
| `v1.7.0` | Fase 9 | Test Runner & Tooling | `zevqir test`, `zevqir check`, `zevqir fmt` dasar | 6 | `[Done]` |
| `v1.8.0` | Fase 9 | Worker & `poll`/`epoll` | Non-blocking I/O loop dan worker pool terbatas Linux | 6 | `[Done]` |
| `v1.9.0` | Fase 9 | Bytecode VM (`.zbc`) | Evaluasi & compiler tree-walk ke bytecode VM stack-based | 7 | `[Done]` |
| `v2.0.0` | Fase 9 | Hardening & Rilis v2 | Audit keamanan HTTP/parser, soak test, rilis stabil bahasa + backend | 7 | `[Done]` |


> Catatan status implementasi `v3.0.0`: seluruh fitur inti (`v0.1.0` sampai `v3.0.0`) sudah selesai dan lolos `make test`, `make e2e` (`12/12`), `test_vm_parity.sh` (`20/20`), `test_lsp.py`, ASan/UBSan, dan Valgrind `0 leak`. Tiga item yang sempat berstatus `[Partial]` pada `v2.0.0` (`v1.4.0` middleware `.zvk`, `v1.8.0` event loop non-blocking `epoll`/`WSAPoll`, dan `v1.9.0` bytecode VM penuh + format `.zbc` di disk) sudah ditutup penuh pada `v2.1.0` sampai `v2.3.0`. Catatan refactor: 8 file sumber saat ini melebihi batas `300 LOC` dan dijadwalkan untuk dipecah sebelum/di awal Fase 12 (`v3.1.0`).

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

1. **Identitas Versi:** `v1.4.0` | Fase 8 | `[Done]` (dituntaskan di `v2.1.0`) | Dependensi: `v1.3.0`.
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

1. **Identitas Versi:** `v1.8.0` | Fase 9 | `[Done]` (dituntaskan di `v2.2.0`) | Dependensi: `v1.7.0`.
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

1. **Identitas Versi:** `v1.9.0` | Fase 9 | `[Done]` (dituntaskan di `v2.3.0`) | Dependensi: `v1.8.0`.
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


---

# Lanjutan Roadmap Zevqir (`v2.0.1` sampai `v5.0.0`)

Aturan kenaikan versi pada lanjutan ini bersifat **berurutan penuh tanpa melompati minor**: `v2.1.0`, `v2.2.0`, `v2.3.0`, ..., `v2.9.0`, `v3.0.0`, `v3.1.0`, ..., `v3.9.0`, `v4.0.0`, `v4.1.0`, ..., `v4.9.0`, `v5.0.0`. Seluruh **Aturan Eksekusi untuk AI Agent** (file utuh, `<= 300 LOC`, `clang -std=c11 -Wall -Wextra -Werror -pedantic`, ASan/UBSan/Valgrind, output ASCII murni tanpa emoji) tetap berlaku penuh.

---

## Tabel Master Roadmap Lanjutan (`v2.0.1` sampai `v5.0.0`)

| Versi | Fase | Tema | Fitur Inti | Estimasi File | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `v2.0.1` | Fase 10 | Windows Native & Installer | Winsock2 penuh, `_fullpath`, binary LSP stdio, `-static`, Inno Setup, Release CI | 10 | `[Done]` |
| `v2.1.0` | Fase 10 | Middleware HTTP & Cookies | Hook `before`/`after` `.zvk`, header/cookie request & response, CORS helper | 6 | `[Done]` |
| `v2.2.0` | Fase 10 | Event Loop Non-Blocking | Multiplexing `epoll` (Linux) + `WSAPoll` (Windows), idle timeout, batas koneksi | 6 | `[Done]` |
| `v2.3.0` | Fase 10 | Bytecode VM Penuh (`.zbc`) & Closure | Anonymous `fn` + upvalue closure, tabel baris RLE `.zbc`, parity 100% | 9 | `[Done]` |
| `v2.4.0` | Fase 10 | Stdlib Produktivitas | `datetime`, `path_*`, `fs_list`/`fs_mkdir`/`fs_remove`, glob/regex dasar, `os_*` | 7 | `[Done]` |
| `v2.5.0` | Fase 10 | Diagnostik & Lint Lanjutan | Stack trace penuh `file:line:col`, lint unused var/unreachable, `--json` CLI | 6 | `[Done]` |
| `v2.6.0` | Fase 11 | Package Manager Lokal | `zevqir.toml`, `init`/`add`/`install`/`update`, `zevqir.lock`, cache `~/.zevqir/pkg` | 8 | `[Done]` |
| `v2.7.0` | Fase 11 | Ekstensi Zed & VS Code v1.5 | Adapter Rust WASM Zed LSP, `redactions.scm`, sinkronisasi highlight & snippet | 8 | `[Done]` |
| `v2.8.0` | Fase 11 | LSP v2 (`zevqir lsp`) | Semantic tokens, signature help, rename simbol, formatting, diagnostik lintas `import` | 7 | `[Done]` |
| `v2.9.0` | Fase 11 | SQLite, HTTP Client & Doc | Adapter SQLite opsional, `http_get`/`http_post`, `zevqir doc` dari komentar `///` | 8 | `[Done]` |
| `v3.0.0` | Fase 11 | Rilis Stabil Runtime v3 | Tutup semua `[Partial]` v2, parity `.zbc` penuh, installer multi-OS & spec v3 | 7 | `[Done]` |
| `v3.1.0` | Fase 12 | `ZFrame` Core & Backend | Window native ala Java `JFrame`, abstraksi `zgui_backend`, headless + Win32 + GTK3 | 8 | `[Planned]` |
| `v3.2.0` | Fase 12 | Kontrol Dasar & Event Klik | `ZPanel`, `ZLabel`, `ZButton`, `on_click(fn)`, `set_text`/`set_enabled`/`set_visible` | 7 | `[Planned]` |
| `v3.3.0` | Fase 12 | Layout Manager | `ZFlowLayout`, `ZBorderLayout`, `ZGridLayout`, `ZBoxLayout`, `padding`/`gap`/resize | 7 | `[Planned]` |
| `v3.4.0` | Fase 12 | Input Teks & Formulir | `ZTextField`, `ZPasswordField`, `ZTextArea`, `on_change`/`on_submit`, tab order | 7 | `[Planned]` |
| `v3.5.0` | Fase 12 | Pilihan, Daftar & Nilai | `ZCheckBox`, `ZRadioButton`/`ZButtonGroup`, `ZComboBox`, `ZList`, `ZSlider`, `ZProgressBar` | 8 | `[Planned]` |
| `v3.6.0` | Fase 13 | Dialog, Menu & Shortcut | `ZOptionPane`, `ZFileChooser`, `ZMenuBar`/`ZMenu`/`ZMenuItem`, `Ctrl+S`, `on_closing` | 9 | `[Planned]` |
| `v3.7.0` | Fase 13 | `ZTable`, Scroll, Tab & Split | `ZTable` (sortir/seleksi), `ZScrollPane`, `ZTabPane`, `ZSplitPane` | 8 | `[Planned]` |
| `v3.8.0` | Fase 13 | `ZCanvas` 2D, Timer & Input | `ZGraphics` (shape/teks/gambar), `ZTimer`, event mouse drag/wheel & keyboard | 8 | `[Planned]` |
| `v3.9.0` | Fase 13 | Theme, DPI & `bank_system_gui` | `ZTheme` Light/Dark, font scaling HiDPI, declarative builder, port ATM GUI `.zvk` | 8 | `[Planned]` |
| `v4.0.0` | Fase 13 | Rilis Stabil `ZFrame` v4 | Suite UI headless + smoke GUI Win32/WSLg, `docs/ZFRAME_GUIDE.md`, `init --gui` | 7 | `[Planned]` |
| `v4.1.0` | Fase 14 | DAP Debugger (`zevqir debug`) | Debug Adapter Protocol stdio, breakpoint, step over/into/out, inspect `Env`/stack | 8 | `[Planned]` |
| `v4.2.0` | Fase 14 | Ekstensi Zed & VS Code v2 | CodeLens Run/Debug per `fn`/`test_*`, Test Explorer UI, inline type hints | 8 | `[Planned]` |
| `v4.3.0` | Fase 14 | Web Playground & Neovim | Build Emscripten `.wasm` playground, plugin `zevqir.nvim`, paket `.vsix` | 9 | `[Planned]` |
| `v4.4.0` | Fase 14 | `ZFrame` Desktop Ekstensi | `ZSystemTray`, `ZClipboard`, `ZNotify`, Drag & Drop file, `ZChart` (bar/line) | 8 | `[Planned]` |
| `v4.5.0` | Fase 14 | Konkurensi Aman & `invoke_later` | `ZThread` worker, `ZChannel` message passing, `ZFrame.invoke_later(fn)` | 9 | `[Planned]` |
| `v4.6.0` | Fase 15 | WebSocket, TLS/HTTPS & SSE | WS server/client, HTTPS opsional (mbedTLS), SSE streaming, multipart upload | 9 | `[Planned]` |
| `v4.7.0` | Fase 15 | Native FFI & Plugin `.zvk` | C ABI `zevqir_ext_api.h`, load `.so`/`.dll`, `zevqir ext install/list/remove` | 8 | `[Planned]` |
| `v4.8.0` | Fase 15 | Standalone App Bundler | `zevqir build --bundle` / `--exe`: satukan `.zbc` + aset + runtime ke 1 binary | 8 | `[Planned]` |
| `v4.9.0` | Fase 15 | Optimasi VM, Profiler & `fix` | Constant folding, peephole pass, `zevqir profile`, `zevqir fix`, audit keamanan | 8 | `[Planned]` |
| `v5.0.0` | Fase 15 | Rilis Ekosistem Lengkap v5 | Bahasa inti + `.zbc` + HTTP/WS/TLS + `ZFrame` + FFI + DAP + Bundler + IDE | 8 | `[Planned]` |

---

## Keputusan Arsitektur `ZFrame` & Ekstensi `[Proposed]`

- **Model `ZFrame` (mirip Java Swing / `JFrame`):** seluruh komponen GUI adalah `ZWidget` berbasis handle integer (`widget_id`) yang dikelola oleh `ZGuiContext` di C11, bukan pointer mentah ke VM `.zvk`. Ini mencegah use-after-free dari callback event `.zvk`.
- **Backend Berlapis (`include/zgui_backend.h`):**
  1. `src/zgui_headless.c` — backend memori tanpa display untuk `make test`, `make e2e`, ASan, dan Valgrind di CI Linux.
  2. `src/zgui_win32.c` — Win32 API native (`user32`, `gdi32`, `comctl32`, `comdlg32`), nol dependency eksternal di `zevqir.exe -static`.
  3. `src/zgui_gtk.c` — backend GTK3 (`pkg-config gtk+-3.0`, opsi build `make gui`) untuk Linux Desktop dan WSLg; build CLI murni (`make`) tetap bisa berjalan tanpa GTK3.
- **Konvensi Sintaks `ZFrame` di `.zvk`:**
  ```text
  let frame = zframe_new("Halo Zevqir", 420, 260);
  let btn = zbutton_new("Klik");
  zbutton_on_click(btn, fn() { zframe_alert(frame, "Tombol ditekan!"); });
  zframe_set_content(frame, btn);
  zframe_show(frame);
  ```
  - `fn` anonymous dan lexical closure (upvalue mutable) disediakan oleh `v2.3.0` sebagai tipe nilai `TYPE_FUNC`, sehingga callback `ZFrame` bisa menangkap variabel lokal secara langsung dan aman.
  - (Di `v3.9.0`, API fungsi dapat dibungkus helper `struct` / builder deklaratif tanpa mematahkan fungsi `zframe_*` dasar.)
- **Standar Ekstensi:** dibedakan tegas menjadi 2 kategori:
  1. **Ekstensi Editor/Tooling** (`extensions/zevqir-zed/`, `extensions/zevqir-vscode/`, `extensions/zevqir-nvim/`, `playground/`).
  2. **Ekstensi Runtime Native** (`.so`/`.dll` melalui C ABI `include/zevqir_ext_api.h` pada `v4.7.0`).

---

## Fase 10: Penyelesaian Runtime, Stdlib & Diagnostik (`v2.0.1` sampai `v2.5.0`)

### `v2.0.1`: Portabilitas Windows Native, Winsock2, Installer Inno Setup & Release CI

1. **Identitas Versi:** `v2.0.1` | Fase 10 | `[Done]` | Dependensi: `v2.0.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menghadirkan distribusi `zevqir.exe` standalone dan installer GUI Windows ala JDK tanpa memaksa user clone repo atau install WSL.
   - In Scope: guard `#ifdef _WIN32` di `src/http_server.c` (Winsock2 penuh), `src/eval_fn.c` (`_fullpath` + `\`), `src/lsp.c` (`_O_BINARY`), fix `-Werror=misleading-indentation` di `src/json_parse.c`, target `make windows`, `assets/zevqir-icon.ico`, `installer/zevqir.iss`, `scripts/install.sh`, `.github/workflows/release.yml` + `SHA256SUMS.txt`.
   - Out of Scope: code signing berbayar, winget/Homebrew/Chocolatey, embedding `.rc` icon di exe.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.0.1` | 8 |
   | `src/http_server.c` | Ubah | Port Winsock2 penuh, `QueryPerformanceCounter`, macro guard `TokenType` | 375 |
   | `src/eval_fn.c` | Ubah | `_fullpath`, `_MAX_PATH`, deteksi drive path Windows | 255 |
   | `src/lsp.c` | Ubah | `_setmode` binary mode untuk `stdin`/`stdout` | 312 |
   | `src/json_parse.c` | Ubah | Pecah baris `for` literal JSON agar lolos GCC `-Werror` | 253 |
   | `Makefile` | Ubah | Target `windows` (`x86_64-w64-mingw32-gcc -static -lws2_32 -lm`) | 95 |
   | `assets/zevqir-icon.ico` | Baru | Ikon multi-ukuran (16-256 px) dari `assets/zevqir-icon.svg` | bin |
   | `installer/zevqir.iss` | Baru | Wizard Inno Setup, cek duplikat `PATH` (`REG_EXPAND_SZ`), klik kanan `Run with Zevqir` | 150 |
   | `scripts/install.sh` | Baru | Installer shell Linux ke `/usr/local/bin` atau `~/.local/bin` | 25 |
   | `.github/workflows/release.yml` | Baru | Build Linux `.tar.gz`, Windows `.exe` installer, dan `SHA256SUMS.txt` | 105 |

4. **Spesifikasi Teknis Mendalam:**
   - Guard `TokenType`: `#define TokenType WinTokenType` sebelum `#include <winsock2.h>/<windows.h>` lalu `#undef TokenType`.
   - Registry `.zvk`: ikon dan menu klik kanan `Run with Zevqir` (`cmd.exe /k ""{app}\zevqir.exe" run "%1""`); asosiasi klik 2x default tidak dicentang.
   - Edge case wajib: `PATH` mempertahankan tipe `REG_EXPAND_SZ` agar `%SystemRoot%` tidak rusak; uninstall hanya menghapus entri `{app}`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh file pada manifest telah ditulis dan terverifikasi.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ .\zevqir.exe --version
   Zevqir v2.0.1
   $ .\zevqir.exe test tests\sample_suite.zvk
   [OK]   test_math_add
   [OK]   test_switch_branch
   [OK]   test_json_roundtrip
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [x] `make test` dan `make e2e` (12/12) lolos di Linux.
   - [x] `zevqir.exe -static` compile 0 warning dan HTTP Winsock2 live (`/health` 200, `POST /health` 405).
   - [x] Push branch `feat/windows-installer` + tag `v2.0.1` ke GitHub (hijau di Actions, installer terpasang di Windows).
9. **Handoff Prompt:**
   > Versi `v2.0.1` sudah selesai di working tree. Jalankan commit/tag `v2.0.1` dan pantau hasil GitHub Actions Release.

---

### `v2.1.0`: Middleware HTTP `.zvk` (`before`/`after`), Header & Cookie API

1. **Identitas Versi:** `v2.1.0` | Fase 10 | `[Done]` | Dependensi: `v2.0.1`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menutup item `[Partial]` `v1.4.0` dengan menyambungkan hook middleware `.zvk` (`http_use`) ke alur request/response serta menyediakan pembacaan header dan cookie.
   - In Scope: `http_use(fn_name)`, short-circuit response dari middleware `before`, modifikasi header respons (`headers` map di return value), parsing `req["headers"]` dan `req["cookies"]`, helper `http_cors(origin)`, serta pemecahan `src/http_server.c` agar kembali `<= 300 LOC`.
   - Out of Scope: WebSocket, TLS/HTTPS, session store database.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.1.0` | 10 |
   | `include/http.h` | Ubah | Daftar middleware `HttpMiddleware`, field headers di `HttpRequest` | 110 |
   | `src/http_parse.c` | Ubah | Simpan seluruh header lowercase + parser `Cookie:` | 220 |
   | `src/http_middleware.c` | Baru | Chain eksekusi `before`/`after`, short-circuit, validasi header CRLF | 210 |
   | `src/http_server.c` | Ubah | Integrasikan middleware & kembalikan ukuran `<= 280 LOC` | 275 |
   | `src/builtins_http.c` | Ubah | Tambah `http_use(fn_name)` dan `http_cors(origin)` | 120 |
   | `tests/test_http_mw.sh` | Baru | Uji middleware auth 401, CORS header, cookie, blok CRLF injection | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - Kontrak handler middleware: `fn mw(req, next) -> map` atau `http_use("before", "auth_fn")` / `http_use("after", "log_fn")` (pilih dua fase eksplisit `before`/`after` agar tidak memerlukan closure dinamis di `v2.1.0`).
   - Jika `before` mengembalikan map berisi `"status"` (mis. `401`), request langsung dibalas tanpa memanggil route handler.
   - Header injection guard: tolak key/value header respons yang mengandung `\r` atau `\n`.
   - Kepemilikan memori: header map `req["headers"]` dan `req["cookies"]` dibebaskan bersama `req_map` setelah request selesai.
   - Edge case wajib: header duplikat digabung atau nilai terakhir konsisten (dokumentasikan); nama header dinormalisasi lowercase; maksimum 64 header per request (lebih dari itu -> `400`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/http.h, src/http_parse.c, src/http_middleware.c`.
   - `Bagian 2/2: src/http_server.c, src/builtins_http.c, tests/test_http_mw.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   fn auth(req) -> map {
     if (!has(req["headers"], "x-api-key")) {
       return {"status": 401, "body": {"ok": false, "error": "unauthorized"}};
     }
     return {};
   }
   http_use("before", "auth");
   ```
   ```text
   $ curl -i -s http://127.0.0.1:18080/secret | head -n 1
   HTTP/1.1 401 Unauthorized
   $ curl -i -s -H "X-Api-Key: dev" http://127.0.0.1:18080/secret | head -n 1
   HTTP/1.1 200 OK
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_http_mw.sh
   make debug && bash tests/test_http_mw.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Middleware `before` bisa memutus request dengan status `401`/`403`.
   - [ ] `headers` dan `cookies` terbaca di handler `.zvk`, header respons dengan CRLF ditolak.
   - [ ] `src/http_server.c` kembali `<= 300 LOC`, Valgrind 0 leak.
   - Commit: `feat(http): add before/after middleware, headers, cookies, and CRLF guard` | Tag: `v2.1.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.1.0` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 2 batch utuh, jaga `src/http_server.c <= 300 LOC`, tetap kompatibel `#ifdef _WIN32` Winsock2, dan lolos `make test` + `tests/test_http_mw.sh`.

---

### `v2.2.0`: Event Loop Non-Blocking (`epoll` Linux + `WSAPoll` Windows)

1. **Identitas Versi:** `v2.2.0` | Fase 10 | `[Done]` | Dependensi: `v2.1.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menutup item `[Partial]` `v1.8.0` dengan mengganti blocking `accept()` menjadi I/O multiplexing non-blocking lintas OS (`epoll` di Linux, `WSAPoll` di Windows) dengan idle timeout dan batas koneksi.
   - In Scope: `include/http_loop.h`, `src/http_loop_linux.c`, `src/http_loop_win.c`, state machine baca/tulis per koneksi, idle timeout 5 detik, batas default 256 koneksi (opsi `--max-conns`).
   - Out of Scope: thread pool worker (baru masuk di `v4.5.0`), HTTP/2, TLS.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.2.0` | 10 |
   | `include/http_loop.h` | Baru | Struct `ConnState`, `LoopConfig`, API `http_loop_run()` | 70 |
   | `src/http_loop_linux.c` | Baru | Backend `epoll_create1`/`epoll_wait` + `O_NONBLOCK` + timeout sweep | 260 |
   | `src/http_loop_win.c` | Baru | Backend `WSAPoll` + `FIONBIO` + timeout sweep | 250 |
   | `src/http_server.c` | Ubah | Pindahkan dispatch request ke callback `http_handle_connection()` | 240 |
   | `Makefile` | Ubah | Link `http_loop_linux.c` di Linux dan `http_loop_win.c` di `windows` | 100 |
   | `tests/test_http_concurrent.sh` | Baru | 1 koneksi lambat + 20 request paralel + cek timeout idle | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - State koneksi: `CONN_READING -> CONN_DISPATCH -> CONN_WRITING -> CONN_CLOSE`.
   - Batas koneksi: jika aktif `>= max_conns`, terima lalu segera kirim `503 Service Unavailable` dan tutup socket.
   - Kepemilikan memori: seluruh `ConnState` aktif disimpan di array `EventLoop` dan dibebaskan bersih saat `g_stop == 1` sebelum `epoll_fd`/listener ditutup.
   - Edge case wajib: `EAGAIN`/`WSAEWOULDBLOCK` bukan error fatal; partial write pada response besar dilanjutkan pada event writable berikutnya; koneksi idle > `idle_timeout_ms` ditutup otomatis.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/http_loop.h, src/http_loop_linux.c, src/http_loop_win.c`.
   - `Bagian 2/2: src/http_server.c, Makefile, tests/test_http_concurrent.sh`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ bash tests/test_http_concurrent.sh
   [OK] 20/20 concurrent requests succeeded with slow client open
   [OK] idle client disconnected after 5s timeout
   [OK] clean shutdown with 0 active fds
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_http_concurrent.sh
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Klien lambat tidak memblokir 20 klien paralel di Linux.
   - [ ] Target `make windows` (backend `WSAPoll`) compile 0 warning.
   - [ ] Valgrind 0 leak dan 0 open fd saat shutdown.
   - Commit: `perf(http): add non-blocking epoll and WSAPoll event loop` | Tag: `v2.2.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.2.0` sesuai manifest file di `ROADMAP.md`. Gunakan `epoll` di Linux dan `WSAPoll` di Windows tanpa dependency eksternal. Kirim 2 batch utuh.

---

### `v2.3.0`: Bytecode VM Penuh, Closure (`OP_CLOSURE`) & Format Disk `.zbc`

1. **Identitas Versi:** `v2.3.0` | Fase 10 | `[Done]` | Dependensi: `v2.2.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menutup item `[Partial]` `v1.9.0` dengan memperluas compiler & VM bytecode agar mencakup seluruh bahasa inti (`let`/`const`, `if`/`else`, `switch`, loop, fungsi, rekursi, array, map, `try`/`catch`), **anonymous `fn` + lexical closure (upvalue)** sebagai fondasi callback `ZFrame`, tabel nomor baris RLE `.zbc` (fondasi stack trace `v2.5.0` & DAP `v4.1.0`), serta serialisasi file `.zbc`.
   - In Scope: `include/bytecode.h`, `src/bc_compiler.c`, `src/bc_compiler_stmt.c`, `src/bc_serial.c`, `src/closure.c`, `src/vm.c`, dukungan `TYPE_FUNC` closure di tree-walk evaluator & VM, subcommand `zevqir compile <file.zvk> -o <out.zbc>`, eksekusi `zevqir run <file.zbc>`, suite parity tree-walk vs VM.
   - Out of Scope: optimasi peephole/constant folding (`v4.9.0`), JIT, AOT C transpiler.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.3.0` | 10 |
   | `include/bytecode.h` | Baru | Enum `OpCode` (`OP_CLOSURE`, `OP_GET_UPVAL`, `OP_SET_UPVAL`), `BcChunk` + `BcLineRun`, header `"ZVBC"` | 130 |
   | `src/closure.c` | Baru | Manajemen `ZClosure` & `ZUpvalue` (open list + close-on-pop untuk variabel lokal mutable) | 180 |
   | `src/bc_compiler.c` | Baru | Lowering AST ekspresi, `fn_expr` closure, upvalue resolve, jump patch, record `lines[]` RLE | 290 |
   | `src/bc_compiler_stmt.c` | Baru | Lowering `fn`, `switch`, `try`/`catch`/`finally`, `struct`, `import` | 260 |
   | `src/bc_serial.c` | Baru | Writer/reader biner `.zbc` little-endian (konstanta, bytecode, file table, RLE `lines[]`) | 250 |
   | `src/vm.c` | Ubah | Call frame stack, closure upvalues, exception table, `bc_line_for_ip()` | 295 |
   | `src/cli.c` | Ubah | Tambah `zevqir compile` dan deteksi `.zbc` di `zevqir run` | 180 |
   | `tests/test_vm_parity.sh` | Baru | Bandingkan stdout dan exit code 18 program tree-walk vs `.zbc` (termasuk mutable closure) | 120 |

4. **Spesifikasi Teknis Mendalam:**
   - EBNF tambahan: `fn_expr = "fn" "(" [ param_list ] ")" [ "->" type_name ] block ;` (menghasilkan nilai `TYPE_FUNC` / `ZClosure`).
   - Upvalue semantics: variabel lokal yang ditangkap closure dipindah dari stack slot ke heap (`close_upvalues`) saat frame keluar sehingga `let n = 0; let inc = fn() { n = n + 1; return n; };` tetap valid di tree-walk maupun `.zbc`.
   - Format header `.zbc` aktual (`ZEVQIR_ZBC_HEADER_SIZE = 28` byte): magic `"ZVBC"` (4B), `uint16_t format_ver = 1`, `uint16_t flags`, `uint32_t const_count`, `uint32_t funcs[0].code_len`, `uint32_t file_count`, `uint32_t funcs[0].line_run_count`, dan `uint32_t crc32` pada offset `24..27`.
   - Tabel baris RLE (`BcLineRun { uint32_t ip_end; uint16_t line; uint16_t file_idx; }`) disimpan langsung di `.zbc` sejak `v2.3.0` agar `v2.5.0` (stack trace) dan `v4.1.0` (DAP `dap_on_line`) tidak memicu perubahan breaking format `.zbc`.
   - Keamanan deserialisasi: tolak file jika magic/versi salah, `code_len > 32 MiB`, `file_idx >= file_count`, atau ada jump target `>= code_len` / index konstanta out-of-bounds.
   - Edge case wajib: stack overflow (> 1024 frame) dan stack underflow mengembalikan `DIAG_RUNTIME` tanpa crash; `try`/`finally` tetap berjalan saat terjadi `return` atau `throw` di dalam blok `try`; closure yang menangkap variabel dalam loop per-iterasi tidak saling menimpa setelah frame ditutup.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/3: include/version.h, include/bytecode.h, src/closure.c, src/bc_serial.c`.
   - `Bagian 2/3: src/bc_compiler.c, src/bc_compiler_stmt.c`.
   - `Bagian 3/3: src/vm.c, src/cli.c, tests/test_vm_parity.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir compile examples/calculator_cli.zvk -o build/calc.zbc
   [OK] Compiled build/calc.zbc (1284 bytes, line map enabled)
   $ bash tests/test_vm_parity.sh
   [OK] parity: 18/18 programs matched (tree-walk == bytecode .zbc, incl. closures)
   ```
   - Kasus error (file `.zbc` rusak):
   ```text
   $ ./build/zevqir run build/corrupt.zbc
   [ERR] build/corrupt.zbc: [IO] invalid .zbc magic header
   (exit code: 3)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_vm_parity.sh
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/zevqir run build/calc.zbc
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 18 skenario parity (termasuk mutable closure, rekursi, `switch`, `try/finally`, array/map) menghasilkan output identik.
   - [ ] `bc_line_for_ip()` mengembalikan `file:line` akurat untuk bytecode `.zbc`.
   - [ ] `.zbc` korup/truncated ditolak rapi tanpa crash di bawah ASan.
   - [ ] Semua file sumber `<= 300 LOC`.
   - Commit: `feat(vm): complete bytecode VM, lexical closures, RLE line table, and .zbc format` | Tag: `v2.3.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.3.0` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 3 batch utuh, sertakan upvalue closure (`src/closure.c`) dan RLE `lines[]` sejak awal di `.zbc`, tetap `-std=c11 -pedantic`, dan pastikan `tests/test_vm_parity.sh` lolos 18/18.

---

### `v2.4.0`: Stdlib Produktivitas (`datetime`, `path_*`, `fs_*`, `glob`/`regex`, `os_*`)

1. **Identitas Versi:** `v2.4.0` | Fase 10 | `[Done]` | Dependensi: `v2.3.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: melengkapi built-in standar agar Zevqir nyaman dipakai untuk skrip otomasi CLI lintas Linux dan Windows tanpa harus shell-out.
   - In Scope: `time_now_ms()`, `date_format(ts, fmt)`, `path_join`, `path_dir`, `path_base`, `path_ext`, `fs_list(dir)`, `fs_mkdir(dir)`, `fs_remove(path)`, `str_match(text, pattern)` (glob + regex subset deterministik), `os_args()`, `os_platform()`.
   - Out of Scope: PCRE penuh dengan backtracking eksponensial (rawan ReDoS), subprocess arbitrary `os_exec` sebelum kebijakan keamanan.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.4.0` | 10 |
   | `src/builtins_time.c` | Baru | `time_now_ms`, `time_sleep_ms`, `date_format`, `date_parse_iso` | 160 |
   | `src/builtins_path.c` | Baru | `path_join`, `path_dir`, `path_base`, `path_ext`, `os_platform`, `os_args` | 190 |
   | `src/builtins_fs.c` | Ubah | Tambah `fs_list`, `fs_mkdir`, `fs_remove` (guard `_WIN32` / POSIX) | 260 |
   | `src/builtins_match.c` | Baru | Glob `*`/`?` dan regex subset linear-time (anti-ReDoS) | 220 |
   | `src/builtins_std.c` | Ubah | Daftarkan dispatcher ke modul baru | 170 |
   | `tests/test_stdlib_v24.zvk` | Baru | Uji seluruh API stdlib baru lintas OS | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - Regex subset mendukung `^`, `$`, `.`, `*`, `+`, `?`, `[a-z]`, `\d`, `\w`, tanpa backreference agar waktu eksekusi selalu terprediksi.
   - `fs_list` mengembalikan `array<string>` nama entri terurut alfabetis tanpa `.` dan `..` (pakai `FindFirstFileA` di Windows, `opendir`/`readdir` di POSIX).
   - Edge case wajib: `fs_remove` gagal bersih jika path tidak ada (`DIAG_IO`); `path_join` menangani separator ganda tanpa `//` berlebih; `date_format` menolak format string kosong.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/builtins_time.c, src/builtins_path.c, src/builtins_match.c`.
   - `Bagian 2/2: src/builtins_fs.c, src/builtins_std.c, tests/test_stdlib_v24.zvk, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   println(os_platform(), path_join("a", "b.zvk"), str_match("app.zvk", "*.zvk"));
   ```
   ```text
   $ ./build/zevqir test tests/test_stdlib_v24.zvk
   [OK]   test_path_helpers
   [OK]   test_time_and_date
   [OK]   test_fs_dir_cycle
   [OK]   test_match_patterns
   Summary: 4 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   ./build/zevqir test tests/test_stdlib_v24.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua fungsi stdlib berjalan identik di Linux dan `make windows`.
   - [ ] `str_match` teruji tidak hang pada input patologis `aaaa...b`.
   - [ ] Valgrind 0 leak.
   - Commit: `feat(stdlib): add datetime, path, dir ops, os helpers, and linear matcher` | Tag: `v2.4.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.4.0` sesuai manifest file di `ROADMAP.md`. Pastikan `fs_list`/`fs_mkdir`/`fs_remove` memiliki guard `#ifdef _WIN32` dan `str_match` bebas ReDoS.

---

### `v2.5.0`: Diagnostik Lanjutan, Lint Statis & Output `--json`

1. **Identitas Versi:** `v2.5.0` | Fase 10 | `[Done]` | Dependensi: `v2.4.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: meningkatkan kualitas pengalaman debugging dan integrasi editor/CI dengan stack trace lengkap, pemeriksaan lint statis di `zevqir check`, dan mode output `--json`.
   - In Scope: stack trace `file:line:col` di setiap frame, lint warnings (`unused_var`, `unused_fn`, `unreachable_code`, `shadow_param`), flag `--json` untuk `check`/`test`, flag `--deny-warnings` untuk CI.
   - Out of Scope: autofix otomatis (`v4.9.0`), LSP v2 (`v2.8.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.5.0` | 10 |
   | `include/lint.h` | Baru | Struct `LintList`, kode aturan `LINT_*`, API `lint_program()` | 60 |
   | `src/lint.c` | Baru | Pass analisis AST (unused, unreachable setelah `return`/`break`, shadow) | 270 |
   | `src/diag.c` | Ubah | Formatter `diag_print_json()` + cetak stack trace multi-frame | 230 |
   | `src/cli.c` | Ubah | Tambah `--json` dan `--deny-warnings` | 195 |
   | `tests/test_lint.sh` | Baru | Uji kode lint, JSON valid, dan exit code `--deny-warnings` | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - Skema JSON diagnostic: `{"severity":"error|warning","code":"LINT_UNUSED_VAR","file":"...","line":3,"col":5,"message":"..."}`.
   - Stack trace VM membaca `bc_line_for_ip()` dari tabel RLE `lines[]` yang sudah disediakan `.zbc` sejak `v2.3.0`.
   - Konvensi suppress: nama variabel diawali `_` (mis. `_unused`) tidak memicu `LINT_UNUSED_VAR`.
   - Edge case wajib: `zevqir check --json` tetap menghasilkan JSON valid bahkan pada syntax error pertama; string pesan/path di-escape lewat `json_escape_str`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/lint.h, src/lint.c`.
   - `Bagian 2/2: src/diag.c, src/cli.c, tests/test_lint.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir check --json examples/unused_sample.zvk
   [{"severity":"warning","code":"LINT_UNUSED_VAR","file":"examples/unused_sample.zvk","line":2,"col":5,"message":"unused variable 'tmp'"}]
   (exit code: 0)
   $ ./build/zevqir check --deny-warnings examples/unused_sample.zvk
   [WARN] examples/unused_sample.zvk:2:5: [LINT_UNUSED_VAR] unused variable 'tmp'
   (exit code: 1)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_lint.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 4 aturan lint akurat dan menghormati prefix `_`.
   - [ ] Output `--json` valid untuk parser JSON standar (`python3 -m json.tool`).
   - [ ] `--deny-warnings` mengembalikan exit code `1` bila ada peringatan.
   - Commit: `feat(diag): add static linter, full stack traces, and --json output` | Tag: `v2.5.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.5.0` sesuai manifest file di `ROADMAP.md`. Gunakan `json_escape_str` yang sudah ada dan jaga seluruh file `<= 300 LOC`.

---

## Fase 11: Package Manager, Ekstensi IDE, SQLite & Rilis `v3.0.0` (`v2.6.0` sampai `v3.0.0`)

### `v2.6.0`: Package Manager Lokal (`zevqir.toml`, `zevqir.lock`, `zevqir add`)

1. **Identitas Versi:** `v2.6.0` | Fase 11 | `[Done]` | Dependensi: `v2.5.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan proyek `.zvk` multi-file mengelola dependensi secara deterministik melalui manifest `zevqir.toml` dan lockfile `zevqir.lock`.
   - In Scope: parser TOML subset untuk `zevqir.toml`, subcommand `zevqir init`, `zevqir add <name> --path <dir> | --git <url>@<rev>`, `zevqir install`, `zevqir list`, resolusi `import "pkg:<name>"` di `eval_import`, cache lokal `~/.zevqir/pkg`.
   - Out of Scope: registry server terpusat, upload/publish paket publik.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.6.0` | 10 |
   | `include/pkg.h` | Baru | Struct `PkgManifest`, `PkgDep`, API `pkg_*` | 65 |
   | `src/pkg_toml.c` | Baru | Parser/writer TOML subset (`[package]`, `[dependencies]`) | 220 |
   | `src/pkg_cmd.c` | Baru | Implementasi `init`, `add`, `install`, `list`, tulis `zevqir.lock` | 260 |
   | `src/eval_fn.c` | Ubah | Resolusi prefix `import "pkg:<name>"` lewat `zevqir.lock` | 280 |
   | `src/cli.c` | Ubah | Parser flag inti saja; delegasikan subcommand ke `cli_dispatch.c` | 160 |
   | `src/cli_dispatch.c` | Baru | Router subcommand (`init`, `add`, `install`, `pkg`, dan ekstensi `v2.9`+) agar `cli.c` tidak jebol 300 LOC | 170 |
   | `tests/test_pkg.sh` | Baru | Uji `init`, `add --path`, `import "pkg:..."`, deteksi konflik versi | 95 |

4. **Spesifikasi Teknis Mendalam:**
   - Format `zevqir.toml`: `[package]` (`name`, `version`, `entry`) dan `[dependencies]` (`foo = { path = "../foo" }`).
   - Keamanan: nama paket wajib `[a-z0-9_-]+` (tolak `..` / `/` agar tidak terjadi path traversal di cache `~/.zevqir/pkg`).
   - Edge case wajib: dependensi circular antar paket ditolak dengan pesan jelas; `zevqir install` gagal rapi bila commit `--git` tidak cocok dengan `zevqir.lock`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/pkg.h, src/pkg_toml.c, src/pkg_cmd.c`.
   - `Bagian 2/2: src/eval_fn.c, src/cli.c, src/cli_dispatch.c, tests/test_pkg.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir init demo_app
   [OK] Created demo_app/zevqir.toml and demo_app/src/main.zvk
   $ ./build/zevqir add mathx --path ../mathx
   [OK] Added dependency 'mathx' -> zevqir.lock updated
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_pkg.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `import "pkg:mathx"` berjalan pada evaluator tree-walk dan compiler `.zbc`.
   - [ ] Nama paket berbahaya (`../evil`) ditolak.
   - [ ] `tests/test_pkg.sh` lolos tanpa leak.
   - Commit: `feat(pkg): add local package manager with zevqir.toml and lockfile` | Tag: `v2.6.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.6.0` sesuai manifest file di `ROADMAP.md`. Tolak path traversal pada nama paket dan jaga `src/pkg_*.c <= 300 LOC`.

---

### `v2.7.0`: Ekstensi Zed & VS Code v1.5 (WASM LSP Adapter & `redactions.scm`)

1. **Identitas Versi:** `v2.7.0` | Fase 11 | `[Done]` | Dependensi: `v2.6.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengeksekusi item tertunda di `docs/EXTENSION_NEXT_PLAN.md` sehingga ekstensi Zed otomatis menyalakan `zevqir lsp` dan menyamarkan literal sensitif saat kolaborasi, sekaligus menyelaraskan ekstensi VS Code dengan keyword `v2.x`.
   - In Scope: crate Rust `extensions/zevqir-zed/Cargo.toml` + `src/lib.rs` (`zed_extension_api` `wasm32-wasip1`), `extension.toml` `[language_servers.zevqir]`, `redactions.scm`, update `syntaxes/zevqir.tmLanguage.json` & `snippets/zevqir.json` untuk stdlib `v2.4.0`.
   - Out of Scope: publish ke registry publik Zed/VS Code Marketplace (`v4.3.0`), DAP debugger (`v4.1.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.7.0` | 10 |
   | `extensions/zevqir-zed/Cargo.toml` | Baru | Konfigurasi `cdylib` + `zed_extension_api` | 20 |
   | `extensions/zevqir-zed/src/lib.rs` | Baru | `language_server_command` untuk mencari `zevqir` di `PATH` dan jalankan `lsp` | 85 |
   | `extensions/zevqir-zed/extension.toml` | Ubah | Daftarkan `[language_servers.zevqir]` | 35 |
   | `extensions/zevqir-zed/languages/zevqir/redactions.scm` | Baru | Masking argumen literal sensitif (`env_get`, password/token) | 30 |
   | `extensions/zevqir-vscode/syntaxes/zevqir.tmLanguage.json` | Ubah | Tambah built-in `v2.1`-`v2.6` dan `///` doc comments | 140 |
   | `extensions/zevqir-vscode/snippets/zevqir.json` | Ubah | Sinkronisasi snippet dari `zevqir-zed` | 200 |
   | `extensions/zevqir-vscode/package.json` | Ubah | Bump versi ekstensi & skema `zevqir.toml` file association | 65 |

4. **Spesifikasi Teknis Mendalam:**
   - `language_server_command`: gunakan `worktree.which("zevqir")` (fallback `"zevqir.exe"` di Windows), kembalikan error jelas bila binary belum terpasang di `PATH`.
   - `redactions.scm`: menandai string literal di `var_decl` bernama `*secret*`/`*token*`/`*password*`/`*key*` dan argumen kedua `env_get`.
   - Edge case wajib: validasi semua JSON/TOML dengan parser ketat; build WASM harus menggunakan `--target wasm32-wasip1`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 8 file manifest lengkap dan sinkron antar Zed & VS Code.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ cargo build --release --target wasm32-wasip1 --manifest-path extensions/zevqir-zed/Cargo.toml
   Finished `release` profile [optimized] target(s)
   $ python3 -m json.tool extensions/zevqir-vscode/package.json > /dev/null && echo "[OK] valid json"
   [OK] valid json
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cargo build --release --target wasm32-wasip1 --manifest-path extensions/zevqir-zed/Cargo.toml
   python3 -m json.tool extensions/zevqir-vscode/syntaxes/zevqir.tmLanguage.json > /dev/null
   python3 -m json.tool extensions/zevqir-vscode/snippets/zevqir.json > /dev/null
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Ekstensi Zed berhasil di-compile ke WASM dan menyalakan `zevqir lsp` otomatis.
   - [ ] `redactions.scm` lolos validasi query Tree-sitter tanpa invalid node type.
   - [ ] JSON VS Code valid 100%.
   - Commit: `feat(ext): add Zed WASM LSP adapter, redactions.scm, and sync VS Code grammar` | Tag: `v2.7.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.7.0` sesuai manifest file di `ROADMAP.md`. Pastikan `Cargo.toml` menggunakan `crate-type = ["cdylib"]` dan target `wasm32-wasip1`.

---

### `v2.8.0`: LSP v2 (`zevqir lsp`): Semantic Tokens, Signature Help, Rename & Workspace Diagnostics

1. **Identitas Versi:** `v2.8.0` | Fase 11 | `[Done]` | Dependensi: `v2.7.0`.
   > Catatan aktual `v2.8.0`/`v3.0.0`: `signatureHelpProvider` dan stub handler-nya dihapus saat audit kode (ditunda ke rilis berikutnya) agar server hanya mengiklankan kapabilitas yang aktif penuh (`documentSymbol`, `formatting`, `rename`, `semanticTokens/full`). Buffer respons memakai `LspBuf` dinamis berbasis `realloc` di `src/lsp_features.c` (`src/lsp_index.c` tidak dibuat; resolusi dilakukan langsung di `src/lsp.c` + `src/lsp_features.c`).
2. **Tujuan & Batas Scope:**
   - Tujuan: menaikkan `zevqir lsp` dari proto minimal menjadi language server harian yang mendukung refactor, format otomatis, dan navigasi lintas file `import`.
   - In Scope: multi-dokumen cache, `textDocument/formatting`, `textDocument/signatureHelp`, `textDocument/rename`, `textDocument/documentSymbol`, `textDocument/semanticTokens/full`, diagnostik lintas `import`, lint warning dari `src/lint.c`.
   - Out of Scope: DAP debugger (`v4.1.0`), call hierarchy graf besar.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.8.0` | 10 |
   | `include/lsp.h` | Ubah | Deklarasi multi-doc store dan modul LSP fitur | 45 |
   | `src/lsp_index.c` | Baru | Indeks simbol fungsi/struct/variabel + resolusi `import` | 260 |
   | `src/lsp_features.c` | Baru | Formatting, signature help, rename, documentSymbol, semanticTokens | 280 |
   | `src/lsp.c` | Ubah | Router JSON-RPC & multi-doc lifecycle (`<= 280 LOC`) | 270 |
   | `tests/test_lsp.py` | Ubah | Tambah uji multi-doc, formatting, rename, signatureHelp, lint warning | 180 |

4. **Spesifikasi Teknis Mendalam:**
   - `documentSymbol`: menampilkan `fn`, `struct`, `const`, `let` top-level dengan range `line:col`.
   - `rename`: validasi identifier baru (`[A-Za-z_][A-Za-z0-9_]*`, bukan keyword) sebelum mengembalikan `WorkspaceEdit`.
   - Kepemilikan memori: batas maksimum 64 dokumen terbuka simultan (evict LRU saat penuh); bebas leak saat `shutdown`/`exit`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/lsp.h, src/lsp_index.c`.
   - `Bagian 2/2: src/lsp_features.c, src/lsp.c, tests/test_lsp.py, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ python3 tests/test_lsp.py
   [OK] initialize / didOpen / diagnostics (with lint warnings)
   [OK] formatting / signatureHelp / documentSymbol / rename / semanticTokens
   [OK] shutdown / exit (exit code 0)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   python3 tests/test_lsp.py
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/zevqir lsp < tests/lsp_sample.in
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 5 fitur LSP baru lolos `tests/test_lsp.py`.
   - [ ] `src/lsp.c`, `src/lsp_index.c`, dan `src/lsp_features.c` masing-masing `<= 300 LOC`.
   - [ ] Valgrind 0 leak dan tetap lolos `_O_BINARY` di Windows.
   - Commit: `feat(lsp): add multi-doc index, formatting, rename, signature help, and semantic tokens` | Tag: `v2.8.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.8.0` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 2 batch utuh dan pertahankan kompatibilitas stdio binary Windows.

---

### `v2.9.0`: HTTP Client, Adapter SQLite Opsional & Generator Dokumentasi (`zevqir doc`)

1. **Identitas Versi:** `v2.9.0` | Fase 11 | `[Done]` | Dependensi: `v2.8.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: melengkapi kebutuhan aplikasi backend penuh dengan HTTP client keluar, penyimpanan SQLite (parameterized query anti-SQLi), dan dokumentasi otomatis dari komentar `///`.
   - In Scope: `http_get(url, headers)` / `http_post(url, body, headers)` (HTTP/1.1 plaintext lintas POSIX/Winsock2), `db_open`/`db_exec`/`db_query`/`db_close` (build flag opsional `WITH_SQLITE=1` agar build core tetap zero-dep), `zevqir doc <path> -o <out.md>`.
   - Out of Scope: HTTPS client (`v4.6.0`), ORM/migration engine.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `2.9.0` | 10 |
   | `src/http_client.c` | Baru | TCP HTTP/1.1 GET/POST dengan timeout, batas response 4 MiB | 270 |
   | `src/builtins_db.c` | Baru | Wrapper `sqlite3` parameterized (`#ifdef ZEVQIR_WITH_SQLITE`) + error jelas bila nonaktif | 220 |
   | `src/docgen.c` | Baru | Ekstrak komentar `///` di atas `fn`/`struct` ke Markdown | 210 |
   | `src/builtins_std.c` | Ubah | Daftarkan `http_get`/`http_post` dan `db_*` | 200 |
   | `src/cli_dispatch.c` | Ubah | Tambah subcommand `zevqir doc` | 190 |
   | `Makefile` | Ubah | Opsi `WITH_SQLITE=1` (`-DZEVQIR_WITH_SQLITE -lsqlite3`) | 110 |
   | `tests/test_v29.sh` | Baru | Uji HTTP client ke server lokal, `docgen`, dan SQLite (bila terpasang) | 100 |

4. **Spesifikasi Teknis Mendalam:**
   - `db_query(conn, sql, params_array)`: **wajib** memakai `sqlite3_prepare_v2` + `sqlite3_bind_*` (tidak boleh interpolasi string SQL).
   - `http_get`/`http_post`: hanya menerima skema `http://` di `v2.9.0` (skema `https://` ditolak eksplisit dengan saran upgrade `v4.6.0`, bukan fallback diam-diam).
   - Edge case wajib: redirect loop dibatasi; DNS error dan timeout 10s mengembalikan `DIAG_IO`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/http_client.c, src/builtins_db.c`.
   - `Bagian 2/2: src/docgen.c, src/builtins_std.c, src/cli.c, Makefile, tests/test_v29.sh`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir doc examples/api.zvk -o docs/API_EXAMPLE.md
   [OK] Generated docs/API_EXAMPLE.md (3 functions)
   $ bash tests/test_v29.sh
   [OK] http_get/http_post roundtrip passed
   [OK] docgen output verified
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_v29.sh
   make clean && make WITH_SQLITE=1
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Build default tetap nol dependency eksternal (`WITH_SQLITE=0`).
   - [ ] `http_get`/`http_post` berfungsi di Linux & `make windows`.
   - [ ] `db_*` menolak interpolasi non-parameterized dan aman pada `WITH_SQLITE=1`.
   - Commit: `feat(net,db,doc): add HTTP client, optional SQLite wrapper, and doc generator` | Tag: `v2.9.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v2.9.0` sesuai manifest file di `ROADMAP.md`. Gunakan `sqlite3_prepare_v2` + bind parameter dan jaga default build tetap tanpa `-lsqlite3`.

---

### `v3.0.0`: Rilis Stabil Runtime v3 (Semua `[Partial]` Tertutup, `.zbc` + LSP v2 + Pkg)

1. **Identitas Versi:** `v3.0.0` | Fase 11 | `[Done]` | Dependensi: `v2.9.0`.
   > Catatan teknis pasca-`v3.0.0` (pra-Fase 12 `v3.1.0`): lakukan refactor pemecahan 8 file `src/*.c` yang saat ini melebihi batas `300 LOC`: `src/parser.c` (445), `src/vm.c` (423), `src/eval.c` (410), `src/bc_compiler_stmt.c` (354), `src/ast.c` (351), `src/eval_fn.c` (325), `src/lsp.c` (318), dan `src/bc_serial.c` (304).
2. **Tujuan & Batas Scope:**
   - Tujuan: mengunci stabilitas runtime CLI/Backend v3 dengan semua `[Partial]` dari `v2.0.0` sudah tertutup penuh (`middleware`, `epoll`/`WSAPoll`, `.zbc` parity 100%, LSP v2, package manager, stdlib lengkap).
   - In Scope: update `docs/LANGUAGE_SPEC.md` (v3), `README.md`, `CHANGELOG.md`, `docs/SECURITY.md`, audit sanitizer penuh (`ASan`/`UBSan`/Valgrind), soak test `v3`, dan paket rilis CI Windows + Linux (plus macOS CLI optional job).
   - Out of Scope: API GUI `ZFrame` (mulai di `v3.1.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.0.0` | 10 |
   | `docs/LANGUAGE_SPEC.md` | Ubah | Spesifikasi penuh `v3.0.0` (`.zbc`, `zevqir.toml`, stdlib, middleware) | 290 |
   | `docs/SECURITY.md` | Ubah | Batas baru (header count, `max_conns`, `.zbc` checksum, SQLite bind) | 160 |
   | `README.md` | Ubah | Panduan instalasi Windows installer + Linux tarball + fitur v3 | 150 |
   | `CHANGELOG.md` | Ubah | Rekap rilis `v2.1.0` sampai `v3.0.0` | 100 |
   | `tests/test_soak_v3.sh` | Baru | 1000 request paralel `epoll` + parity `.zbc` + `lsp` + `pkg` | 120 |
   | `.github/workflows/release.yml` | Ubah | Tambah smoke test `.zbc` & `tests/test_lsp.py` sebelum rilis | 125 |

4. **Spesifikasi Teknis Mendalam:**
   - Kriteria rilis: nol `[Partial]` tersisa pada baris `v0.1.0` sampai `v3.0.0`.
   - Seluruh angka performa/memori di dokumen wajib berasal dari eksekusi nyata.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 7 file manifest utuh; tidak ada perubahan semantik bahasa baru di tag `v3.0.0`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --version
   Zevqir v3.0.0
   $ bash tests/test_soak_v3.sh
   [OK] soak v3: 1000/1000 concurrent requests, 0 leaks, 0 crashes
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_vm_parity.sh && bash tests/test_soak_v3.sh
   make debug && bash tests/test_e2e.sh
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua suite unit, E2E, parity `.zbc`, LSP, lint, pkg, HTTP concurrent, dan soak v3 lolos.
   - [ ] Valgrind 0 leak, ASan/UBSan 0 error.
   - [ ] GitHub Actions `v3.0.0` mengunggah installer Windows, tarball Linux, dan `SHA256SUMS.txt`.
   - Commit: `release: Zevqir v3.0.0 full runtime, .zbc VM, LSP v2, and pkg manager` | Tag: `v3.0.0`.
9. **Handoff Prompt:**
   > Finalisasi Zevqir `v3.0.0` sesuai manifest file di `ROADMAP.md`. Sinkronkan seluruh dokumentasi dan jalankan soak test v3 sebelum tagging.

---

## Fase 12: `ZFrame` Core — Window Native, Kontrol Dasar & Layout (`v3.1.0` sampai `v3.5.0`)

### `v3.1.0`: Fondasi `ZFrame` & Event Loop Window (Ala Java `JFrame`)

1. **Identitas Versi:** `v3.1.0` | Fase 12 | `[Planned]` | Dependensi: `v3.0.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: membangun fondasi window desktop native **`ZFrame`** di Zevqir dengan abstraksi backend bersih agar kode `.zvk` bisa membuka jendela aplikasi di Windows (Win32 API) dan Linux/WSLg (GTK3) serta tetap dapat diuji di CI headless.
   - In Scope: `include/zgui.h`, `include/zgui_backend.h`, `src/zgui_core.c`, `src/zgui_headless.c`, `src/zgui_win32.c`, `src/zgui_gtk.c`, API `zframe_new(title, w, h)`, `zframe_set_title`, `zframe_set_size`, `zframe_set_resizable`, `zframe_set_icon`, `zframe_show`, `zframe_close`, `zframe_on_close(fn)`, target `make gui`.
   - Out of Scope: tombol/label/layout (`v3.2.0`-`v3.3.0`), canvas 2D (`v3.8.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.1.0` | 10 |
   | `include/zgui.h` | Baru | Handle `ZWidgetId`, `ZGuiContext`, API publik untuk built-in `.zvk` | 85 |
   | `include/zgui_backend.h` | Baru | Vtable `ZGuiBackend` (`init`, `create_window`, `show`, `run_loop`, `destroy`) | 75 |
   | `src/zgui_core.c` | Baru | Registry widget handle (`MAX_WIDGETS = 4096`), callback dispatcher aman | 240 |
   | `src/zgui_headless.c` | Baru | Backend memori untuk CI/test tanpa display (`ZEVQIR_GUI=headless`) | 190 |
   | `src/zgui_win32.c` | Baru | Backend Win32 API native (`RegisterClassExW`, `CreateWindowExW`, `GetMessageW`) | 260 |
   | `src/zgui_gtk.c` | Baru | Backend GTK3 (`#ifdef ZEVQIR_GUI_GTK`, `gtk_window_new`, `gtk_main`) | 220 |
   | `src/builtins_gui.c` | Baru | Binding built-in `zframe_*` ke runtime `.zvk` | 150 |

4. **Spesifikasi Teknis Mendalam:**
   - Identitas widget memakai handle integer ber-generation (`uint32_t id = (gen << 16) | slot`) untuk menangkap *stale handle* tanpa use-after-free.
   - `make` default tetap memakai backend headless (0 dep eksternal di server Linux); `make gui` mengaktifkan GTK3 di Linux/WSLg; `make windows` selalu mengaktifkan Win32 (`-lgdi32 -luser32 -lcomctl32 -lcomdlg32`).
   - Kepemilikan memori: `ZGuiContext` membebaskan seluruh callback dan widget saat `zgui_shutdown()` setelah event loop selesai.
   - Edge case wajib: ukuran jendela `<= 0` ditolak (`DIAG_TYPE`); memanggil `zframe_show` dua kali tidak membuat window duplikat; error runtime di dalam callback `on_close` dicetak rapi via `diag_print` tanpa memicu crash native.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/3: include/version.h, include/zgui.h, include/zgui_backend.h, src/zgui_core.c`.
   - `Bagian 2/3: src/zgui_headless.c, src/zgui_win32.c`.
   - `Bagian 3/3: src/zgui_gtk.c, src/builtins_gui.c, Makefile, tests/test_zframe_core.zvk`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let win = zframe_new("Zevqir App", 480, 320);
   zframe_set_resizable(win, true);
   zframe_on_close(win, fn() { println("window closed"); });
   zframe_show(win);
   ```
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir run examples/gui_hello.zvk
   [OK] ZFrame headless: created 'Zevqir App' (480x320), closed cleanly
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir run examples/gui_hello.zvk
   make gui && make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Backend headless, Win32, dan GTK3 semua compile 0 warning.
   - [ ] Stale handle ditolak rapi (`DIAG_RUNTIME`), Valgrind 0 leak pada mode headless.
   - [ ] `src/zgui_*.c` masing-masing `<= 300 LOC`.
   - Commit: `feat(gui): add ZFrame core, backend vtable, headless/Win32/GTK3 drivers` | Tag: `v3.1.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.1.0` sesuai manifest file di `ROADMAP.md`. Bagi menjadi 3 batch utuh; pastikan `zgui_win32.c` nol dependency eksternal selain library Win32 standar.

---

### `v3.2.0`: Kontrol Dasar `ZPanel`, `ZLabel`, `ZButton` & Event Klik

1. **Identitas Versi:** `v3.2.0` | Fase 12 | `[Planned]` | Dependensi: `v3.1.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menambahkan komponen UI paling dasar agar aplikasi `ZFrame` bisa menampilkan teks, mengelompokkan kontrol di panel, dan merespons klik tombol.
   - In Scope: `zpanel_new()`, `zpanel_add(panel, child)`, `zlabel_new(text)`, `zbutton_new(text)`, `zbutton_on_click(btn, fn)`, `zwidget_set_text`, `zwidget_get_text`, `zwidget_set_enabled`, `zwidget_set_visible`, `zframe_set_content(frame, widget)`, API simulasi klik `zgui_test_click(btn)` khusus mode headless.
   - Out of Scope: layout manager multi-strategi (`v3.3.0`), text field (`v3.4.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.2.0` | 10 |
   | `include/zgui.h` | Ubah | Tipe widget `PANEL`/`LABEL`/`BUTTON` dan properti dasar | 120 |
   | `src/zgui_core.c` | Ubah | Tree parent-child & guard anti-cycle `zpanel_add` | 280 |
   | `src/zgui_headless.c` | Ubah | State tree + `zgui_test_click()` untuk verifikasi CI | 240 |
   | `src/zgui_win32.c` | Ubah | Kontrol `STATIC`/`BUTTON` + `WM_COMMAND` (`BN_CLICKED`) | 295 |
   | `src/zgui_gtk.c` | Ubah | `GtkBox`/`GtkLabel`/`GtkButton` + signal `clicked` | 270 |
   | `src/builtins_gui.c` | Ubah | Binding `zpanel_*`, `zlabel_*`, `zbutton_*`, `zwidget_*` | 230 |

4. **Spesifikasi Teknis Mendalam:**
   - Anti-cycle guard: `zpanel_add(p, p)` atau menambahkan ancestor sebagai child wajib ditolak (`DIAG_RUNTIME`).
   - Klik tombol memicu callback `.zvk` dengan menangkap error lewat `Diagnostic` agar exception tidak memutus message pump OS.
   - Edge case wajib: tombol disabled (`set_enabled(btn, false)`) tidak memicu `on_click` baik di Win32, GTK3, maupun headless.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui.h, src/zgui_core.c, src/zgui_headless.c`.
   - `Bagian 2/2: src/zgui_win32.c, src/zgui_gtk.c, src/builtins_gui.c`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let f = zframe_new("Counter", 300, 160);
   let p = zpanel_new();
   let lbl = zlabel_new("Count: 0");
   let btn = zbutton_new("+1");
   let n = 0;
   zbutton_on_click(btn, fn() {
     n = n + 1;
     zwidget_set_text(lbl, "Count: " + to_string(n));
   });
   zpanel_add(p, lbl);
   zpanel_add(p, btn);
   zframe_set_content(f, p);
   zframe_show(f);
   ```
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_controls.zvk
   [OK]   test_button_click_updates_label
   [OK]   test_disabled_button_ignores_click
   Summary: 2 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_controls.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `ZLabel`, `ZButton`, `ZPanel` berfungsi identik di headless, Win32, dan GTK3.
   - [ ] Disabled button dan cycle parent-child ditangani benar.
   - Commit: `feat(gui): add ZPanel, ZLabel, ZButton and click event dispatch` | Tag: `v3.2.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.2.0` sesuai manifest file di `ROADMAP.md`. Bagi 2 batch utuh dan sertakan guard anti-cycle `zpanel_add`.

---

### `v3.3.0`: Sistem Layout Manager (`Flow`, `Border`, `Grid`, `Box`)

1. **Identitas Versi:** `v3.3.0` | Fase 12 | `[Planned]` | Dependensi: `v3.2.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menghadirkan sistem tata letak otomatis ala Java Swing (`FlowLayout`, `BorderLayout`, `GridLayout`, `BoxLayout`) sehingga antarmuka tidak memakai koordinat piksel hardcoded dan rapi saat jendela di-resize.
   - In Scope: `include/zgui_layout.h`, `src/zgui_layout.c` (engine hitung geometri murni C11!), `zpanel_set_layout`, `zpanel_add_region(p, child, "NORTH"|"SOUTH"|"EAST"|"WEST"|"CENTER")`, properti `padding`, `gap`, auto-reflow pada `WM_SIZE` / `size-allocate`.
   - Out of Scope: CSS Grid/Flexbox penuh, drag-resize splitter (`v3.7.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.3.0` | 10 |
   | `include/zgui_layout.h` | Baru | Struct `ZRect`, `ZLayoutSpec`, enum `ZLayoutKind`, region Border | 65 |
   | `src/zgui_layout.c` | Baru | Algoritma `flow`, `border`, `grid`, `box` murni (tanpa dependensi OS!) | 270 |
   | `src/zgui_win32.c` | Ubah | Terapkan `MoveWindow` saat `WM_SIZE` memakai `zgui_layout_compute()` | 295 |
   | `src/zgui_gtk.c` | Ubah | Gunakan `GtkFixed` + hasil `zgui_layout_compute()` agar identik lintas OS | 290 |
   | `src/builtins_gui.c` | Ubah | Binding `zlayout_*`, `zpanel_set_layout`, `zpanel_add_region` | 265 |
   | `tests/test_zgui_layout.c` | Baru | Unit test angka geometri exact (`ZRect`) untuk 4 layout & resize | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - Menghitung seluruh geometri di satu modul C11 murni (`src/zgui_layout.c`) menjamin tampilan Windows, GTK3, dan headless **konsisten 100%**.
   - Edge case wajib: panel tanpa ukuran (0x0) atau tanpa child tidak memicu pembagian nol (`GridLayout(0, 0)` ditolak `DIAG_TYPE`); `BorderLayout` memastikan `CENTER` minimal berukuran `0x0` (tidak pernah negatif).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui_layout.h, src/zgui_layout.c, tests/test_zgui_layout.c`.
   - `Bagian 2/2: src/zgui_win32.c, src/zgui_gtk.c, src/builtins_gui.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let root = zpanel_new();
   zpanel_set_layout(root, zlayout_border(8, 6));
   zpanel_add_region(root, zlabel_new("Header"), "NORTH");
   zpanel_add_region(root, zbutton_new("OK"), "SOUTH");
   ```
   ```text
   $ ./build/test_zgui_layout
   [OK] test_zgui_layout: flow/border/grid/box 18 assertions passed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   make debug && valgrind --leak-check=full --error-exitcode=1 ./build/test_zgui_layout
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 4 layout lolos uji geometri exact `ZRect` termasuk kasus resize sempit & kosong.
   - [ ] Tidak ada nilai lebar/tinggi negatif pada output `zgui_layout_compute()`.
   - Commit: `feat(gui): add cross-platform Flow/Border/Grid/Box layout engine` | Tag: `v3.3.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.3.0` sesuai manifest file di `ROADMAP.md`. Pusatkan perhitungan `ZRect` di `src/zgui_layout.c` tanpa OS call agar teruji murni di C11.

---

### `v3.4.0`: Input Teks & Formulir (`ZTextField`, `ZPasswordField`, `ZTextArea`)

1. **Identitas Versi:** `v3.4.0` | Fase 12 | `[Planned]` | Dependensi: `v3.3.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan pembuatan form interaktif seperti login, kalkulator, dan editor catatan langsung di `ZFrame`.
   - In Scope: `ztextfield_new(placeholder)`, `zpassword_new(placeholder)`, `ztextarea_new(rows, cols)`, `zwidget_get_text`, `zwidget_set_text`, `zwidget_on_change(fn)`, `zwidget_on_submit(fn)` (Enter di single-line), `zwidget_set_readonly`, `zwidget_focus`, urutan fokus Tab.
   - Out of Scope: rich text formatting, syntax highlighting editor dalam `ZTextArea`.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.4.0` | 10 |
   | `include/zgui.h` | Ubah | Enum `TEXTFIELD`/`PASSWORD`/`TEXTAREA` dan event `CHANGE`/`SUBMIT` | 150 |
   | `src/zgui_headless.c` | Ubah | API `zgui_test_type(widget, text)` dan simulasi submit | 280 |
   | `src/zgui_win32_ctrl.c` | Baru | Pemecahan kontrol Win32 (`EDIT`, `ES_PASSWORD`, `ES_MULTILINE`, `EN_CHANGE`) | 250 |
   | `src/zgui_win32.c` | Ubah | Delegate kontrol input ke `zgui_win32_ctrl.c` | 260 |
   | `src/zgui_gtk.c` | Ubah | `GtkEntry`, `gtk_entry_set_visibility(false)`, `GtkTextView` | 295 |
   | `src/builtins_gui_input.c` | Baru | Binding built-in form input (menjaga `builtins_gui.c <= 300 LOC`) | 220 |

4. **Spesifikasi Teknis Mendalam:**
   - UTF-8 safety: pada Win32 konversi `wchar_t` (`MultiByteToWideChar`/`WideCharToMultiByte` `CP_UTF8`) agar karakter teks non-ASCII tetap aman.
   - `ZPasswordField`: tidak pernah mencetak isi teks ke log debug internal.
   - Edge case wajib: teks panjang > 64 KiB di `ZTextArea` dialokasikan dinamis (tanpa buffer statis tetap); `readonly` menolak modifikasi user tetapi tetap mengizinkan `zwidget_set_text` dari kode `.zvk`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui.h, src/zgui_headless.c, src/builtins_gui_input.c`.
   - `Bagian 2/2: src/zgui_win32_ctrl.c, src/zgui_win32.c, src/zgui_gtk.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   let user = ztextfield_new("Username");
   let pass = zpassword_new("Password");
   zwidget_on_submit(pass, fn() {
     println("Login:", zwidget_get_text(user));
   });
   ```
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_input.zvk
   [OK]   test_textfield_change_and_submit
   [OK]   test_password_masked_flag
   Summary: 2 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_input.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua 3 kontrol teks dan event `on_change`/`on_submit` lolos uji headless dan compile Win32/GTK3.
   - [ ] Teks panjang > 64 KiB tidak terpotong di buffer tetap.
   - Commit: `feat(gui): add ZTextField, ZPasswordField, and ZTextArea controls` | Tag: `v3.4.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.4.0` sesuai manifest file di `ROADMAP.md`. Pecah kode Win32 ke `src/zgui_win32_ctrl.c` agar seluruh file tetap `<= 300 LOC`.

---

### `v3.5.0`: Kontrol Pilihan, Daftar & Nilai (`CheckBox`, `Radio`, `ComboBox`, `List`, `Slider`, `ProgressBar`)

1. **Identitas Versi:** `v3.5.0` | Fase 12 | `[Planned]` | Dependensi: `v3.4.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: melengkapi komponen kontrol standar seperti Java Swing (`JCheckBox`, `JRadioButton`, `ButtonGroup`, `JComboBox`, `JList`, `JSlider`, `JProgressBar`).
   - In Scope: `zcheckbox_new`, `zradio_new`, `zbuttongroup_new`/`add`, `zcombobox_new(items)`, `zlist_new(items)`, `zslider_new(min, max, val)`, `zprogress_new(max)`, event `on_value_change`/`on_select`, getter/setter nilai & index.
   - Out of Scope: `ZTable` multi-kolom (`v3.7.0`), tree view.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.5.0` | 10 |
   | `include/zgui.h` | Ubah | Enum kontrol pilihan/nilai & `ZButtonGroup` | 180 |
   | `src/zgui_core.c` | Ubah | Eksklusivitas radio dalam `ZButtonGroup` & clamp slider/progress | 295 |
   | `src/zgui_headless.c` | Ubah | Helper test pilih checkbox/radio/combo/slider | 295 |
   | `src/zgui_win32_ctrl.c` | Ubah | Kontrol Win32 `BS_AUTOCHECKBOX`, `BS_AUTORADIOBUTTON`, `COMBOBOX`, `LISTBOX`, `TRACKBAR_CLASSW`, `PROGRESS_CLASSW` | 295 |
   | `src/zgui_gtk_ctrl.c` | Baru | Pemecahan kontrol GTK3 (`GtkCheckButton`, `GtkComboBoxText`, `GtkScale`, dll.) | 250 |
   | `src/builtins_gui_input.c` | Ubah | Binding built-in kontrol pilihan/nilai | 290 |
   | `tests/test_zgui_select.zvk` | Baru | Uji mutual exclusion radio, bounds combo/list, clamp slider | 75 |

4. **Spesifikasi Teknis Mendalam:**
   - `ZButtonGroup`: saat satu `ZRadioButton` dipilih, semua sibling lain di grup yang sama otomatis `false`.
   - `ZSlider` & `ZProgressBar`: nilai di-clamp ke `[min, max]`; `min >= max` ditolak (`DIAG_TYPE`).
   - Edge case wajib: `zcombobox_get_selected` mengembalikan `-1` saat belum ada item dipilih; indeks di luar rentang pada `set_selected` mengembalikan `DIAG_RUNTIME`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui.h, src/zgui_core.c, src/zgui_headless.c`.
   - `Bagian 2/2: src/zgui_win32_ctrl.c, src/zgui_gtk_ctrl.c, src/builtins_gui_input.c, tests/test_zgui_select.zvk, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_select.zvk
   [OK]   test_radio_group_exclusion
   [OK]   test_slider_clamp_and_progress
   [OK]   test_combobox_selection
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_select.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Mutual exclusion radio, clamp slider/progress, dan bounds combo/list teruji.
   - [ ] `comctl32` (`InitCommonControlsEx`) dipanggil benar di Win32.
   - Commit: `feat(gui): add checkbox, radio group, combo, list, slider, and progress bar` | Tag: `v3.5.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.5.0` sesuai manifest file di `ROADMAP.md`. Pecah kontrol GTK3 ke `src/zgui_gtk_ctrl.c` dan pastikan `InitCommonControlsEx` aktif di Win32.

---

## Fase 13: `ZFrame` Lengkap — Dialog, Menu, Table, Canvas 2D & Rilis `v4.0.0` (`v3.6.0` sampai `v4.0.0`)

### `v3.6.0`: Dialog Native (`ZOptionPane`, `ZFileChooser`), Menu Bar & Shortcut

1. **Identitas Versi:** `v3.6.0` | Fase 13 | `[Planned]` | Dependensi: `v3.5.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menghadirkan dialog sistem ala `JOptionPane` & `JFileChooser`, menu bar (`ZMenuBar`/`ZMenu`/`ZMenuItem`), popup klik kanan, dan shortcut keyboard (`Ctrl+S`, `F5`).
   - In Scope: `zdialog_alert`, `zdialog_confirm` (bool), `zdialog_prompt` (string|null), `zfile_open(filter)`, `zfile_save(filter)`, `zmenubar_new`, `zmenu_new`, `zmenuitem_new(label, shortcut, fn)`, `zframe_set_menubar`, `zframe_on_closing(fn)` (dapat membatalkan close bila return `false`).
   - Out of Scope: custom modal builder bebas (`v3.9.0`), drag-and-drop file (`v4.4.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.6.0` | 10 |
   | `src/zgui_win32_dlg.c` | Baru | `MessageBoxW`, `GetOpenFileNameW`, `GetSaveFileNameW`, `HMENU`, `ACCEL` | 260 |
   | `src/zgui_gtk_dlg.c` | Baru | `GtkMessageDialog`, `GtkFileChooserDialog`, `GtkMenuBar`, `GtkAccelGroup` | 240 |
   | `src/zgui_headless.c` | Ubah | Backend inti headless; pindahkan mock dialog/OS ke `zgui_headless_ext.c` | 220 |
   | `src/zgui_headless_ext.c` | Baru | Queue respon mock dialog, file chooser, dan event lanjutan (`<= 250 LOC`) | 140 |
   | `src/builtins_gui_dlg.c` | Baru | Binding `zdialog_*`, `zfile_*`, `zmenu*` | 230 |
   | `include/zgui_backend.h` | Ubah | Tambah method vtable dialog, menu, dan closing cancel | 105 |
   | `Makefile` | Ubah | Tambah file baru & pastikan `-lcomdlg32` aktif di `windows` | 115 |
   | `tests/test_zgui_dlg.zvk` | Baru | Uji alert/confirm/prompt, open/save cancel, cancel `on_closing` | 70 |

4. **Spesifikasi Teknis Mendalam:**
   - `zfile_open` / `zfile_save` mengembalikan `null` saat user menekan Cancel (bukan melempar error runtime).
   - Format filter: `"Zevqir Files (*.zvk)|*.zvk|All Files (*.*)|*.*"`.
   - `on_closing`: mengembalikan `false` membatalkan penutupan jendela (berguna untuk konfirmasi *"Ada perubahan belum disimpan"*).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui_backend.h, src/zgui_win32_dlg.c, src/zgui_gtk_dlg.c`.
   - `Bagian 2/2: src/zgui_headless.c, src/zgui_headless_ext.c, src/builtins_gui_dlg.c, Makefile, tests/test_zgui_dlg.zvk`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_dlg.zvk
   [OK]   test_confirm_and_prompt
   [OK]   test_file_chooser_cancel_returns_null
   [OK]   test_on_closing_veto
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_dlg.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua dialog native dan cancel flow mengembalikan tipe nilai tepat (`bool`/`string`/`null`).
   - [ ] Shortcut menu bar memicu callback tanpa bentrok teks input.
   - Commit: `feat(gui): add ZOptionPane dialogs, ZFileChooser, menu bar, and shortcuts` | Tag: `v3.6.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.6.0` sesuai manifest file di `ROADMAP.md`. Pastikan `GetOpenFileNameW` di Win32 tidak memodifikasi working directory (`OFN_NOCHANGEDIR`).

---

### `v3.7.0`: `ZTable`, `ZScrollPane`, `ZTabPane` & `ZSplitPane`

1. **Identitas Versi:** `v3.7.0` | Fase 13 | `[Planned]` | Dependensi: `v3.6.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mendukung aplikasi bisnis/data (seperti mutasi transaksi bank, inventory, atau log viewer) dengan tabel sortir/seleksi, area scroll, tab multi-halaman, dan panel geser.
   - In Scope: `ztable_new(columns)`, `ztable_set_rows(tbl, rows)`, `ztable_on_select(tbl, fn)`, `ztable_sort_by(tbl, col, asc)`, `zscroll_new(child)`, `ztab_new()`/`ztab_add(tab, title, child)`, `zsplit_new(orient, first, second, ratio)`.
   - Out of Scope: virtual table jutaan baris, inline cell editing kompleks.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.7.0` | 10 |
   | `src/zgui_table.c` | Baru | Model data `ZTableModel`, sortir stabil numerik/teks, seleksi baris | 240 |
   | `src/zgui_win32_adv.c` | Baru | `WC_LISTVIEWW` (`LVS_REPORT`), `WC_TABCONTROLW`, scroll container, split bar | 280 |
   | `src/zgui_gtk_adv.c` | Baru | `GtkTreeView`, `GtkScrolledWindow`, `GtkNotebook`, `GtkPaned` | 260 |
   | `src/builtins_gui_adv.c` | Baru | Binding `ztable_*`, `zscroll_*`, `ztab_*`, `zsplit_*` | 230 |
   | `include/zgui_backend.h` | Ubah | Tambah method vtable container lanjutan | 130 |
   | `Makefile` | Ubah | Daftarkan sumber baru | 120 |
   | `tests/test_zgui_table.zvk` | Baru | Uji sortir kolom, baris kosong, seleksi, tab switching | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - `ZTableModel`: menolak baris dengan jumlah kolom != jumlah header (`DIAG_TYPE`).
   - Sortir angka mendeteksi kolom numerik vs string secara konsisten dan bersifat stabil.
   - Edge case wajib: `zsplit_new` meng-clamp rasio awal ke `[0.1, 0.9]`; tabel dengan 0 baris tetap render header rapi tanpa crash.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui_backend.h, src/zgui_table.c, src/builtins_gui_adv.c`.
   - `Bagian 2/2: src/zgui_win32_adv.c, src/zgui_gtk_adv.c, Makefile, tests/test_zgui_table.zvk`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_table.zvk
   [OK]   test_table_sort_numeric_and_text
   [OK]   test_table_column_mismatch_rejected
   [OK]   test_tab_and_split_ratio
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_table.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `ZTable` sortir, seleksi, mismatch validation, `ZTabPane`, `ZSplitPane`, dan `ZScrollPane` lolos uji.
   - [ ] Semua file sumber `<= 300 LOC`.
   - Commit: `feat(gui): add ZTable, ZScrollPane, ZTabPane, and ZSplitPane` | Tag: `v3.7.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.7.0` sesuai manifest file di `ROADMAP.md`. Pisahkan model tabel ke `src/zgui_table.c` agar bebas OS call.

---

### `v3.8.0`: `ZCanvas` 2D Drawing, `ZTimer` & Event Mouse/Keyboard

1. **Identitas Versi:** `v3.8.0` | Fase 13 | `[Planned]` | Dependensi: `v3.7.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan grafik kustom, visualisasi data, game 2D sederhana, dan animasi di atas `ZCanvas` dengan loop repaint berbasis `ZTimer`.
   - In Scope: `zcanvas_new(w, h)`, `zcanvas_on_paint(c, fn)`, `zcanvas_repaint(c)`, command draw (`zdraw_clear`, `zdraw_line`, `zdraw_rect`, `zdraw_fill_rect`, `zdraw_circle`, `zdraw_text`, `zdraw_image` BMP/PNG dasar), `ztimer_new(ms, fn)`/`start`/`stop`, event `on_mouse_down`/`move`/`up`/`wheel`, `on_key_down`/`up`.
   - Out of Scope: WebGL/OpenGL 3D shader, audio mixer.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.8.0` | 10 |
   | `include/zgui_draw.h` | Baru | Struct command list `ZDrawCmd`, warna RGBA, API `zdraw_*` | 70 |
   | `src/zgui_draw.c` | Baru | Buffer command list 2D lintas OS (double-buffered, zero flicker) | 220 |
   | `src/zgui_win32_draw.c` | Baru | Renderer GDI double-buffer (`CreateCompatibleDC`), `SetTimer`, mouse/key events | 280 |
   | `src/zgui_gtk_draw.c` | Baru | Renderer Cairo di `GtkDrawingArea`, `g_timeout_add`, mouse/key events | 260 |
   | `src/builtins_gui_draw.c` | Baru | Binding `zcanvas_*`, `zdraw_*`, `ztimer_*` | 240 |
   | `Makefile` | Ubah | Link file baru + cek `-lgdi32` (Win32) / Cairo dari `gtk+-3.0` | 125 |
   | `tests/test_zgui_draw.zvk` | Baru | Verifikasi command list headless, warna hex invalid, timer tick/stop | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - Setiap frame `on_paint` merekam `ZDrawCmd` ke buffer bersih lalu di-flush sekaligus ke double-buffer Win32/Cairo agar bebas flicker.
   - Warna mendukung string `"#RRGGBB"` atau `"#RRGGBBAA"`; string invalid mengembalikan `DIAG_TYPE`.
   - Edge case wajib: `ztimer_new` menolak interval `< 1` ms; memanggil `ztimer_stop` saat callback berjalan tidak memicu double-free; ukuran command list dibatasi (default 16.384 cmd/frame).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zgui_draw.h, src/zgui_draw.c, src/builtins_gui_draw.c`.
   - `Bagian 2/2: src/zgui_win32_draw.c, src/zgui_gtk_draw.c, Makefile, tests/test_zgui_draw.zvk`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_draw.zvk
   [OK]   test_canvas_command_list
   [OK]   test_invalid_hex_color_rejected
   [OK]   test_timer_ticks_and_stop
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_draw.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Double-buffer Win32 & Cairo bebas flicker dan bebas GDI handle leak.
   - [ ] `ZDrawCmd` headless memvalidasi jumlah & parameter setiap command.
   - Commit: `feat(gui): add ZCanvas 2D draw list, ZTimer, and mouse/keyboard events` | Tag: `v3.8.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.8.0` sesuai manifest file di `ROADMAP.md`. Pastikan `DeleteDC`/`DeleteObject` selalu dipanggil di `zgui_win32_draw.c` agar bebas GDI leak.

---

### `v3.9.0`: Theming Light/Dark, HiDPI Scaling & `examples/bank_system_gui.zvk`

1. **Identitas Versi:** `v3.9.0` | Fase 13 | `[Planned]` | Dependensi: `v3.8.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: merapikan tampilan aplikasi `ZFrame` dengan tema Light/Dark terpadu, DPI scaling di monitor resolusi tinggi, helper gaya per widget, dan contoh aplikasi nyata lengkap **`examples/bank_system_gui.zvk`** (versi desktop dari `bank_system.zvk`).
   - In Scope: `ztheme_set("light"|"dark"|map)`, `zwidget_set_style(w, map)` (`bg`, `fg`, `font_size`, `font_family`, `bold`), DPI awareness (`SetProcessDpiAwarenessContext` di Win32, scale factor di GTK3), declarative builder helper (`examples/ui_builder.zvk`), dan `examples/bank_system_gui.zvk`.
   - Out of Scope: CSS engine penuh, stylesheet eksternal dengan media queries.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `3.9.0` | 10 |
   | `src/zgui_theme.c` | Baru | Palet default Light/Dark, validasi hex, DPI scale helper | 190 |
   | `src/zgui_win32.c` | Ubah | Per-monitor DPI awareness & `WM_CTLCOLOR*` brush cache | 295 |
   | `src/zgui_gtk.c` | Ubah | Apply `GtkCssProvider` dari `ZTheme` & widget style | 295 |
   | `src/builtins_gui.c` | Ubah | Tambah `ztheme_set`, `ztheme_get`, `zwidget_set_style` | 290 |
   | `examples/bank_system_gui.zvk` | Baru | Aplikasi ATM BCA GUI lengkap (login PIN, tarik, transfer, riwayat `ZTable`) | 220 |
   | `tests/test_zgui_theme.zvk` | Baru | Uji switch Light/Dark, style invalid, alur ATM GUI headless | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - `ZTheme` bawaan menjaga rasio kontras teks/latar >= 4.5:1 di kedua tema (Light dan Dark).
   - Cache `HBRUSH` di Win32 dibebaskan saat tema berubah atau window dihancurkan.
   - `examples/bank_system_gui.zvk` memanfaatkan `ZFrame`, `ZPasswordField`, `ZTabPane`, `ZButton`, `ZTable`, `ZOptionPane`, dan `ZTheme`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/zgui_theme.c, src/zgui_win32.c, src/zgui_gtk.c`.
   - `Bagian 2/2: src/builtins_gui.c, examples/bank_system_gui.zvk, tests/test_zgui_theme.zvk, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_theme.zvk
   [OK]   test_theme_light_dark_switch
   [OK]   test_bank_gui_login_and_withdraw
   Summary: 2 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_theme.zvk
   make gui && make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Switch tema Light/Dark memperbarui warna widget tanpa restart app.
   - [ ] `examples/bank_system_gui.zvk` lolos alur ATM lengkap di mode headless.
   - Commit: `feat(gui): add Light/Dark theming, HiDPI scaling, and bank_system_gui example` | Tag: `v3.9.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v3.9.0` sesuai manifest file di `ROADMAP.md`. Pastikan `HBRUSH` di-cache dan dibebaskan bersih saat ganti tema.

---

### `v4.0.0`: Rilis Stabil `ZFrame` v4 (`docs/ZFRAME_GUIDE.md` & `zevqir init --gui`)

1. **Identitas Versi:** `v4.0.0` | Fase 13 | `[Planned]` | Dependensi: `v3.9.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengunci API `ZFrame` v4 sebagai framework desktop GUI stabil di Zevqir lengkap dengan panduan pengguna, template proyek GUI, dan verifikasi lintas platform.
   - In Scope: flag `zevqir init <name> --gui`, `docs/ZFRAME_GUIDE.md`, `tests/test_gui_suite.sh`, pembaruan `README.md`, `CHANGELOG.md`, `docs/LANGUAGE_SPEC.md`, dan build CI artifact `windows-gui`.
   - Out of Scope: System Tray/Drag-Drop (`v4.4.0`), `invoke_later` multithread (`v4.5.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.0.0` | 10 |
   | `src/pkg_cmd.c` | Ubah | Tambah template `zevqir init <name> --gui` | 290 |
   | `docs/ZFRAME_GUIDE.md` | Baru | Panduan lengkap `ZFrame`, layout, dialog, `ZTable`, `ZCanvas`, tema | 280 |
   | `tests/test_gui_suite.sh` | Baru | Jalankan seluruh test `ZFrame` headless di bawah ASan & Valgrind | 80 |
   | `README.md` | Ubah | Tambahkan bagian desktop `ZFrame` & tangkapan/contoh kode singkat | 180 |
   | `CHANGELOG.md` | Ubah | Rekap rilis `v3.1.0` sampai `v4.0.0` | 120 |
   | `.github/workflows/release.yml` | Ubah | Jalankan `tests/test_gui_suite.sh` sebelum rilis | 135 |

4. **Spesifikasi Teknis Mendalam:**
   - API `zframe_*`, `zpanel_*`, `zlayout_*`, `zwidget_*`, `zdialog_*`, `ztable_*`, `zcanvas_*`, `ztheme_*` dikunci (perubahan breaking berikutnya hanya boleh di `v5.0.0` atau mayor berikutnya).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 7 file manifest utuh dan sinkron dengan binary `v4.0.0`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir init kasir_app --gui
   [OK] Created kasir_app/zevqir.toml and kasir_app/src/main.zvk (ZFrame template)
   $ bash tests/test_gui_suite.sh
   [OK] ZFrame headless suite: 100% passed, 0 leaks
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_gui_suite.sh
   make gui && make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `zevqir init --gui` menghasilkan app siap jalan.
   - [ ] Seluruh test GUI headless lolos Valgrind 0 leak dan ASan 0 error.
   - [ ] Smoke manual window asli terverifikasi minimal di Win32 atau WSLg.
   - Commit: `release: Zevqir v4.0.0 stable ZFrame desktop GUI` | Tag: `v4.0.0`.
9. **Handoff Prompt:**
   > Finalisasi Zevqir `v4.0.0` sesuai manifest file di `ROADMAP.md`. Pastikan `docs/ZFRAME_GUIDE.md` mencerminkan signature fungsi aktual tanpa mengarang fitur.

---

## Fase 14: DAP Debugger, Ekstensi Ekosistem & Concurrency (`v4.1.0` sampai `v4.5.0`)

### `v4.1.0`: DAP Debugger (`zevqir debug`)

1. **Identitas Versi:** `v4.1.0` | Fase 14 | `[Planned]` | Dependensi: `v4.0.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menghadirkan pengalaman debug visual (breakpoint, step over/into/out, watch variabel, call stack) di Zed dan VS Code melalui Debug Adapter Protocol (DAP) over stdio.
   - In Scope: `include/dap.h`, `src/dap.c`, hook step/breakpoint di `src/vm.c` dan `src/eval.c`, perintah `zevqir debug` (`initialize`, `launch`, `setBreakpoints`, `threads`, `stackTrace`, `scopes`, `variables`, `continue`, `next`, `stepIn`, `stepOut`, `disconnect`).
   - Out of Scope: reverse debugging, remote TCP attach lintas host.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.1.0` | 10 |
   | `include/dap.h` | Baru | Tabel breakpoint, mode step, callback hook VM/evaluator | 65 |
   | `src/dap_state.c` | Baru | Penyimpanan breakpoint `file:line`, filter frame, inspect variabel | 210 |
   | `src/dap.c` | Baru | Protocol loop JSON-RPC `Content-Length` DAP (binary mode di Windows) | 280 |
   | `src/vm.c` | Ubah | Panggil `dap_on_line()` bila debugger aktif | 295 |
   | `src/cli_dispatch.c` | Ubah | Tambah subcommand `zevqir debug` | 210 |
   | `tests/test_dap.py` | Baru | Skenario setBreakpoint -> launch -> hit -> variables -> step -> exit | 150 |
   | `Makefile` | Ubah | Daftarkan `src/dap*.c` | 130 |

4. **Spesifikasi Teknis Mendalam:**
   - Saat debugger tidak aktif (`ctx->dap == NULL`), overhead hook hanya 1 perbandingan pointer per baris. Pemetaan IP ke baris langsung memakai `bc_line_for_ip()` dari tabel RLE `.zbc` (`v2.3.0`) tanpa mengubah format file.
   - Framing DAP memakai `Content-Length: ...\r\n\r\n` dan `_setmode(_O_BINARY)` di Windows (memakai pola `src/lsp.c`).
   - Edge case wajib: breakpoint pada baris kosong/komentar diselesaikan ke baris executable berikutnya atau ditandai `verified: false`; `disconnect` saat paused keluar bersih tanpa deadlock.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/dap.h, src/dap_state.c, src/dap.c`.
   - `Bagian 2/2: src/vm.c, src/cli.c, tests/test_dap.py, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ python3 tests/test_dap.py
   [OK] initialize / setBreakpoints / launch
   [OK] stopped at examples/hello.zvk:2 (reason=breakpoint)
   [OK] scopes / variables -> nama="Akmal Raditya Wijaya"
   [OK] next / continue / terminated
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   python3 tests/test_dap.py
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua perintah DAP inti lolos `tests/test_dap.py`.
   - [ ] `src/dap.c` dan `src/dap_state.c` masing-masing `<= 300 LOC`.
   - [ ] Valgrind 0 leak pada sesi debug penuh.
   - Commit: `feat(debug): add stdio DAP debugger with breakpoints and stepping` | Tag: `v4.1.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.1.0` sesuai manifest file di `ROADMAP.md`. Bagi 2 batch utuh dan gunakan binary stdio mode di Windows.

---

### `v4.2.0`: Ekstensi Zed & VS Code v2 (CodeLens, Test Explorer & Inlay Hints)

1. **Identitas Versi:** `v4.2.0` | Fase 14 | `[Planned]` | Dependensi: `v4.1.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: meningkatkan ekstensi VS Code dan Zed ke level IDE harian dengan tombol Run/Debug langsung di atas fungsi `fn`/`test_*`, panel Test Explorer, inline type hints, dan konfigurasi debugger otomatis.
   - In Scope: LSP `textDocument/inlayHint` & `textDocument/codeLens`, client TypeScript minimal di `extensions/zevqir-vscode/src/extension.ts` (LSP + DAP + Test Explorer dari `zevqir test --json`), update `extensions/zevqir-zed/src/lib.rs` (DAP adapter & runnable `ZFrame`).
   - Out of Scope: publish marketplace & Neovim (`v4.3.0`).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.2.0` | 10 |
   | `src/lsp_features.c` | Ubah | Tambah `textDocument/inlayHint` (inferensi tipe `let`) & `codeLens` | 295 |
   | `extensions/zevqir-vscode/src/extension.ts` | Baru | Aktivasi LSP, DAP debug config, CodeLens Run/Debug, Test Controller | 240 |
   | `extensions/zevqir-vscode/package.json` | Ubah | Kontribusi `debuggers`, `commands`, `menus`, `activationEvents` | 140 |
   | `extensions/zevqir-vscode/tsconfig.json` | Baru | Konfigurasi build TypeScript ekstensi | 20 |
   | `extensions/zevqir-zed/src/lib.rs` | Ubah | Tambah `get_dap_binary` untuk `zevqir debug` | 140 |
   | `extensions/zevqir-zed/languages/zevqir/runnables.scm` | Ubah | Capture `fn main` & `test_*` untuk tombol gutter run | 45 |
   | `tests/test_lsp_v2.py` | Baru | Uji `inlayHint` dan `codeLens` | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - `inlayHint`: menampilkan tipe hasil inferensi untuk deklarasi `let x = ...;` tanpa anotasi eksplisit.
   - `TestController` VS Code memanggil `zevqir test --json <file>` agar status lulus/gagal langsung muncul per item di sidebar.
   - Edge case wajib: bila binary `zevqir` belum ada di `PATH`, ekstensi menampilkan pesan error jelas + tautan GitHub Releases (tanpa crash/loop restart).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/lsp_features.c, tests/test_lsp_v2.py, extensions/zevqir-zed/*`.
   - `Bagian 2/2: extensions/zevqir-vscode/package.json, tsconfig.json, src/extension.ts`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ python3 tests/test_lsp_v2.py
   [OK] inlayHint returned ': int' for 'let count = 10;'
   [OK] codeLens returned Run/Test commands for fn main and test_add
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   python3 tests/test_lsp_v2.py
   cargo build --release --target wasm32-wasip1 --manifest-path extensions/zevqir-zed/Cargo.toml
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `inlayHint` dan `codeLens` lolos uji `tests/test_lsp_v2.py`.
   - [ ] Ekstensi VS Code compile bersih `tsc --noEmit` dan Zed WASM build sukses.
   - Commit: `feat(ext): add CodeLens, Test Explorer, inlay hints, and DAP integration` | Tag: `v4.2.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.2.0` sesuai manifest file di `ROADMAP.md`. Tulis seluruh file ekstensi Zed & VS Code utuh tanpa placeholder.

---

### `v4.3.0`: Web Playground (`.wasm`), Plugin Neovim & Paket `.vsix`

1. **Identitas Versi:** `v4.3.0` | Fase 14 | `[Planned]` | Dependensi: `v4.2.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memperluas jangkauan pengguna sehingga Zevqir bisa dicoba langsung di browser tanpa install apa pun, dipakai di Neovim, dan di-install via paket `.vsix` resmi.
   - In Scope: target build Emscripten `playground/` (HTML/CSS/JS minimal + `zevqir_wasm.c` sandboxed tanpa akses filesystem/network), plugin `extensions/zevqir-nvim/` (`ftdetect`, `syntax`/Tree-sitter, LSP/DAP config), script packaging `scripts/package-vscode.sh` (`.vsix`), panduan PR ikon `.zvk` ke `material-icon-theme`.
   - Out of Scope: backend cloud sandbox untuk eksekusi `.zvk`, publish akun publisher berbayar.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.3.0` | 10 |
   | `src/zevqir_wasm.c` | Baru | Entrypoint C11 ke Emscripten (`zevqir_eval_mem(src)` + capture stdout/stderr) | 110 |
   | `playground/index.html` | Baru | UI minimalis editor + console output + tombol Run & contoh snippet | 120 |
   | `playground/app.js` | Baru | Loader WASM, sandboxed runner, share URL base64 hash | 140 |
   | `extensions/zevqir-nvim/ftdetect/zevqir.lua` | Baru | Deteksi ekstensi `.zvk` -> filetype `zevqir` | 10 |
   | `extensions/zevqir-nvim/lua/zevqir/init.lua` | Baru | Setup `nvim-lspconfig`, `nvim-dap`, dan perintah `:ZevqirRun` | 110 |
   | `extensions/zevqir-nvim/README.md` | Baru | Panduan instalasi via `lazy.nvim` | 50 |
   | `scripts/package-vscode.sh` | Baru | Compile TypeScript & paketkan `zevqir-vscode.vsix` via `vsce` | 35 |
   | `docs/MARKETPLACE_GUIDE.md` | Baru | Checklist publish Zed extension, VS Code `.vsix`, & PR icon theme | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - Sandbox WASM wajib mematikan `fs_*`, `http_*`, `env_*`, dan memasang `--max-steps 100000` default agar tab browser tidak freeze pada infinite loop.
   - `playground/index.html` bersih tanpa tracker/dependency CDN berat.
   - Edge case wajib: kode dengan infinite loop di playground berhenti rapi dengan pesan `exceeded max execution steps`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/zevqir_wasm.c, playground/index.html, playground/app.js`.
   - `Bagian 2/2: extensions/zevqir-nvim/*, scripts/package-vscode.sh, docs/MARKETPLACE_GUIDE.md`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ emcc --version && make wasm
   [OK] Built playground/dist/zevqir.wasm
   $ bash scripts/package-vscode.sh
   [OK] Packaged dist/zevqir-vscode-4.3.0.vsix
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   make wasm
   bash scripts/package-vscode.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `zevqir_wasm.c` menolak `fs_*`/`http_*` dan menahan infinite loop via `--max-steps`.
   - [ ] Plugin Neovim bebas error syntax Lua.
   - [ ] Paket `.vsix` dan dokumentasi marketplace siap dipakai.
   - Commit: `feat(ext): add WASM playground, Neovim plugin, and VSIX packager` | Tag: `v4.3.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.3.0` sesuai manifest file di `ROADMAP.md`. Pastikan build WASM mematikan I/O berisiko dan membatasi langkah eksekusi.

---

### `v4.4.0`: `ZFrame` Desktop Ekstensi (`SystemTray`, `Clipboard`, `Notify`, Drag & Drop, `ZChart`)

1. **Identitas Versi:** `v4.4.0` | Fase 14 | `[Planned]` | Dependensi: `v4.3.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: menambah integrasi OS modern pada aplikasi desktop `ZFrame` serta widget visualisasi data bawaan (`ZChart`).
   - In Scope: `zclipboard_get()`/`set(text)`, `znotify(title, body)`, `ztray_new(icon, tooltip)`/`add_item`/`show`/`hide`, event `zframe_on_drop_files(frame, fn)` (menerima `array<string>` path file), dan `zchart_new("bar"|"line", labels, values)` di atas `ZCanvas`.
   - Out of Scope: WebView browser terbenam, audio recording.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.4.0` | 10 |
   | `src/zgui_win32_os.c` | Baru | `OpenClipboard`, `Shell_NotifyIconW` (tray/toast), `WM_DROPFILES` | 250 |
   | `src/zgui_gtk_os.c` | Baru | `GtkClipboard`, `libnotify`/status icon, `drag-data-received` | 230 |
   | `src/zgui_headless_ext.c` | Ubah | Mock clipboard, tray menu, notification log, drag-drop event | 220 |
   | `src/zgui_chart.c` | Baru | Renderer `ZChart` bar/line ke `ZDrawCmd` (grid, axis, label) | 220 |
   | `src/builtins_gui_ext.c` | Baru | Binding `zclipboard_*`, `znotify`, `ztray_*`, `zframe_on_drop_files`, `zchart_*` | 230 |
   | `Makefile` | Ubah | Link `src/zgui_win32_os.c` / `src/zgui_gtk_os.c` / `zgui_chart.c` | 135 |
   | `tests/test_zgui_ext.zvk` | Baru | Uji clipboard, notify, tray, drop files, chart mismatch validation | 85 |

4. **Spesifikasi Teknis Mendalam:**
   - `ZChart`: panjang `labels` != panjang `values` ditolak (`DIAG_TYPE`); nilai negatif dan dataset kosong digambar tanpa pembagian nol.
   - `Shell_NotifyIconW(NIM_DELETE, ...)` wajib dipanggil saat exit/destroy agar ikon ghost tidak tertinggal di taskbar Windows.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/zgui_chart.c, src/builtins_gui_ext.c, tests/test_zgui_ext.zvk`.
   - `Bagian 2/2: src/zgui_win32_os.c, src/zgui_gtk_os.c, src/zgui_headless_ext.c, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_ext.zvk
   [OK]   test_clipboard_roundtrip
   [OK]   test_drop_files_event
   [OK]   test_chart_bar_and_line
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_zgui_ext.zvk
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Semua fitur OS integration dan `ZChart` lolos headless & compile Win32/GTK3.
   - [ ] Tray icon dibersihkan saat shutdown Windows.
   - Commit: `feat(gui): add clipboard, notify, system tray, drag-drop, and ZChart` | Tag: `v4.4.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.4.0` sesuai manifest file di `ROADMAP.md`. Pastikan `NIM_DELETE` selalu dipanggil saat aplikasi keluar di Win32.

---

### `v4.5.0`: Konkurensi Aman (`ZThread`, `ZChannel`) & `ZFrame.invoke_later`

1. **Identitas Versi:** `v4.5.0` | Fase 14 | `[Planned]` | Dependensi: `v4.4.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan tugas berat (download HTTP, parsing file besar, kalkulasi) berjalan di background thread tanpa membekukan UI `ZFrame` ataupun menyebabkan data race pada `Env`.
   - In Scope: `include/zthread.h`, `src/zthread.c` (`pthread` di Linux, Win32 threads di Windows), `zchannel_new(cap)`/`send`/`recv`/`close`, `zspawn(fn_name, arg)` (mengirim salinan nilai serialized/deep-clone ke VM terisolasi!), `zframe_invoke_later(frame, fn)` (mirip `SwingUtilities.invokeLater`!).
   - Out of Scope: shared mutable global state antar thread (sengaja dilarang demi keamanan memori), async/await keyword.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.5.0` | 10 |
   | `include/zthread.h` | Baru | Abstraksi mutex, condvar, thread, `ZChannel`, queue `invoke_later` | 75 |
   | `src/zthread.c` | Baru | Bounded channel MPMC & isolasi clone `ZValue` lintas thread | 260 |
   | `src/builtins_thread.c` | Baru | Binding `zchannel_*`, `zspawn`, `zjoin`, `zframe_invoke_later` | 210 |
   | `src/zgui_invoke.c` | Baru | Helper queue drain `invoke_later` untuk menjaga driver Win32/GTK `<= 280 LOC` | 90 |
   | `src/zgui_win32.c` | Ubah | 10-line hook `PostMessageW(WM_APP + 1)` ke `zgui_invoke_drain()` | 275 |
   | `src/zgui_gtk.c` | Ubah | 10-line hook `g_idle_add` ke `zgui_invoke_drain()` | 275 |
   | `Makefile` | Ubah | Link `-lpthread` di Linux | 140 |
   | `tests/test_thread.zvk` | Baru | Uji producer-consumer channel, join error propagation, `invoke_later` | 90 |

4. **Spesifikasi Teknis Mendalam:**
   - Model *share-nothing message passing*: setiap worker `zspawn` menjalankan `EvalContext`/`VmState` sendiri sehingga tidak perlu global interpreter lock dan bebas data race pada `Env`/`ZMap`.
   - `zframe_invoke_later` wajib mengeksekusi callback `.zvk` **di thread UI utama** (bukan di worker thread).
   - Edge case wajib: `zchannel_send` pada channel yang sudah ditutup mengembalikan `DIAG_RUNTIME`; batas default 64 worker aktif agar tidak fork/thread bomb.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zthread.h, src/zthread.c, src/builtins_thread.c`.
   - `Bagian 2/2: src/zgui_invoke.c, src/zgui_win32.c, src/zgui_gtk.c, Makefile, tests/test_thread.zvk`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ZEVQIR_GUI=headless ./build/zevqir test tests/test_thread.zvk
   [OK]   test_channel_producer_consumer
   [OK]   test_worker_invoke_later_ui_thread
   [OK]   test_closed_channel_error
   Summary: 3 passed, 0 failed
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   ZEVQIR_GUI=headless ./build/zevqir test tests/test_thread.zvk
   clang -std=c11 -Wall -Wextra -Werror -pedantic -fsanitize=thread -Iinclude src/*.c -lpthread -lm -o build/zevqir_tsan
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Bebas data race pada ThreadSanitizer (`-fsanitize=thread`).
   - [ ] `invoke_later` terbukti berjalan di thread UI pada Windows dan GTK3.
   - Commit: `feat(concurrency): add share-nothing ZThread, ZChannel, and invoke_later` | Tag: `v4.5.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.5.0` sesuai manifest file di `ROADMAP.md`. Gunakan isolasi state VM per worker (tanpa shared mutable `Env`) dan verifikasi dengan TSan.

---

## Fase 15: Jaringan Lanjutan, Native FFI, Bundler & Rilis `v5.0.0` (`v4.6.0` sampai `v5.0.0`)

### `v4.6.0`: WebSocket, TLS/HTTPS Opsional, SSE & Multipart Upload

1. **Identitas Versi:** `v4.6.0` | Fase 15 | `[Planned]` | Dependensi: `v4.5.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memodernisasi lapisan jaringan Zevqir agar mendukung aplikasi real-time (chat/live dashboard), upload file, dan koneksi HTTPS aman.
   - In Scope: RFC 6455 WebSocket handshake + frame text/ping/pong/close (`http_ws`, `ws_send`, `ws_connect`), SSE helper (`http_sse_send`), multipart/form-data parser (batas file 16 MiB), TLS opsional (`WITH_TLS=1` memakai `mbedTLS`/`OpenSSL` sehingga build default tetap zero-dep).
   - Out of Scope: HTTP/3 QUIC, implementasi kriptografi TLS buatan sendiri (dilarang demi keamanan).
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.6.0` | 10 |
   | `include/tls.h` | Baru | Abstraksi `ZTlsCtx`/`ZTlsConn` (plain atau `#ifdef ZEVQIR_WITH_TLS`) | 50 |
   | `src/tls_mbedtls.c` | Baru | Implementasi TLS client/server opsional via mbedTLS (validasi sertifikat ON default) | 220 |
   | `src/http_ws.c` | Baru | SHA-1 + Base64 handshake RFC 6455 + framing WebSocket | 270 |
   | `src/http_multipart.c` | Baru | Parser streaming boundary `multipart/form-data` (batas 16 MiB) | 240 |
   | `src/http_client.c` | Ubah | Dukung `https://` saat `WITH_TLS=1` | 295 |
   | `src/builtins_ws.c` | Baru | Binding `http_ws`, `ws_send`, `ws_connect`, `http_sse_send` | 180 |
   | `Makefile` | Ubah | Opsi `WITH_TLS=1` | 145 |
   | `tests/test_ws_multipart.sh` | Baru | Uji WebSocket echo, SSE event, dan upload multipart + reject oversized | 110 |

4. **Spesifikasi Teknis Mendalam:**
   - TLS client **wajib** memverifikasi sertifikat host secara default (tidak boleh `verify=none` default).
   - WebSocket server wajib menangani masking bit dari client dan menolak frame > `ZEVQIR_WS_MAX_FRAME` (1 MiB) dengan kode close `1009`.
   - Edge case wajib: nama file pada `Content-Disposition` disanitasi (buang `../` dan path separator) agar aman dari path traversal.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/tls.h, src/tls_mbedtls.c, src/http_ws.c`.
   - `Bagian 2/2: src/http_multipart.c, src/http_client.c, src/builtins_ws.c, Makefile, tests/test_ws_multipart.sh`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ bash tests/test_ws_multipart.sh
   [OK] WebSocket echo roundtrip (masked client frame)
   [OK] Multipart upload saved safely with sanitized filename
   [OK] Oversized frame rejected with close code 1009
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_ws_multipart.sh
   make clean && make WITH_TLS=1
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] WebSocket, SSE, dan multipart lolos ASan/UBSan dan Valgrind 0 leak.
   - [ ] Build default tetap nol dependency eksternal (`WITH_TLS=0`).
   - Commit: `feat(net): add WebSocket, SSE, multipart parser, and optional mbedTLS` | Tag: `v4.6.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.6.0` sesuai manifest file di `ROADMAP.md`. Jangan pernah menulis kriptografi TLS sendiri; gunakan `mbedTLS` di balik `WITH_TLS=1`.

---

### `v4.7.0`: Native FFI & Sistem Ekstensi Plugin `.zvk` (`.so`/`.dll`)

1. **Identitas Versi:** `v4.7.0` | Fase 15 | `[Planned]` | Dependensi: `v4.6.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: membuka pintu ekosistem pihak ketiga agar developer bisa menulis ekstensi native C/Rust (`.so` di Linux, `.dll` di Windows) untuk menambah fitur ke Zevqir tanpa memodifikasi compiler inti.
   - In Scope: header C ABI stabil `include/zevqir_ext_api.h` (`ZEVQIR_EXT_ABI_VERSION = 1`), loader dinamis (`dlopen`/`dlsym` POSIX, `LoadLibraryW`/`GetProcAddress` Win32), subcommand `zevqir ext install/list/remove`, contoh ekstensi `examples/ext_hello/`, verifikasi ABI version & izin eksplisit `--allow-ffi`.
   - Out of Scope: sandbox OS penuh (seccomp/AppContainer) untuk kode native tidak tepercaya.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.7.0` | 10 |
   | `include/zevqir_ext_api.h` | Baru | Kontrak C ABI berversi (`ZExtHostApi`, `zevqir_ext_init`) | 120 |
   | `src/ext_loader.c` | Baru | Loader `.so`/`.dll`, cek versi ABI, registrasi fungsi ekstensi | 240 |
   | `src/ext_cmd.c` | Baru | Perintah `zevqir ext install/list/remove` di `~/.zevqir/ext` | 190 |
   | `src/cli_dispatch.c` | Ubah | Tambah `ext` & flag `--allow-ffi` | 230 |
   | `examples/ext_hello/ext_hello.c` | Baru | Contoh plugin native 1 fungsi (`hello_native(name)`) | 45 |
   | `tests/test_ext.sh` | Baru | Compile `.so`, tolak tanpa `--allow-ffi`, jalankan dengan `--allow-ffi`, uji ABI mismatch | 90 |
   | `Makefile` | Ubah | Link `-ldl` di Linux | 150 |

4. **Spesifikasi Teknis Mendalam:**
   - Keamanan default: pemuatan plugin `.so`/`.dll` **ditolak** kecuali user menyertakan `--allow-ffi` atau mengizinkannya di `zevqir.toml`.
   - Plugin wajib mengekspor simbol `zevqir_ext_abi_version()` yang cocok dengan `ZEVQIR_EXT_ABI_VERSION`; jika tidak cocok, plugin langsung di-unload (`DIAG_IO`).
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/zevqir_ext_api.h, src/ext_loader.c, src/ext_cmd.c`.
   - `Bagian 2/2: src/cli.c, examples/ext_hello/ext_hello.c, tests/test_ext.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir run examples/use_ext.zvk
   [ERR] [IO] native extension blocked (pass --allow-ffi to enable)
   $ ./build/zevqir run --allow-ffi examples/use_ext.zvk
   [OK] hello_native -> Halo dari C plugin!
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   bash tests/test_ext.sh
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Ekstensi ditolak tanpa `--allow-ffi`, berjalan dengan `--allow-ffi`.
   - [ ] Mismatch ABI ditolak aman sebelum `zevqir_ext_init`.
   - Commit: `feat(ext): add versioned C ABI native extension loader and ext CLI` | Tag: `v4.7.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.7.0` sesuai manifest file di `ROADMAP.md`. Pertahankan `--allow-ffi` sebagai opt-in eksplisit dan dukung `dlopen` + `LoadLibraryW`.

---

### `v4.8.0`: Standalone App Bundler (`zevqir build --bundle`)

1. **Identitas Versi:** `v4.8.0` | Fase 15 | `[Planned]` | Dependensi: `v4.7.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: memungkinkan developer mempublikasikan aplikasi CLI, backend HTTP, maupun desktop `ZFrame` sebagai **1 file executable mandiri** (user akhir tidak perlu meng-install Zevqir!).
   - In Scope: `zevqir build <entry.zvk> -o <app>` (compile ke `.zbc` -> append payload terindeks ke salinan stub runtime `zevqir` dengan magic trailer `"ZVBD"` + offset + CRC32), deteksi otomatis self-bundle saat executable dijalankan (`src/main.c`), opsi `--icon` (Windows) & `--gui` (subsystem `WINDOWS` tanpa console hitam di Win32!).
   - Out of Scope: cross-compile Linux->Windows tanpa stub Windows yang tersedia, installer MSI otomatis per app.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.8.0` | 10 |
   | `include/bundle.h` | Baru | Format trailer `"ZVBD"`, tabel aset tertanam, API `bundle_*` | 65 |
   | `src/bundle.c` | Baru | Writer/reader payload `.zbc` + aset statis dari ekor binary sendiri | 260 |
   | `src/main.c` | Ubah | Cek self-bundle sebelum `cli_parse_args()` | 160 |
   | `src/cli_dispatch.c` | Ubah | Tambah subcommand `zevqir build <entry> -o <out> [--gui]` | 250 |
   | `tests/test_bundle.sh` | Baru | Build standalone `hello_app`, pindahkan ke `/tmp`, jalankan tanpa source `.zvk` | 90 |
   | `Makefile` | Ubah | Tambah `src/bundle.c` | 155 |

4. **Spesifikasi Teknis Mendalam:**
   - Format trailer 24 byte di akhir executable: `uint64_t payload_offset`, `uint64_t payload_len`, `uint32_t crc32`, magic `"ZVBD"` (4B).
   - Keamanan: verifikasi CRC32 dan batas `payload_offset < file_size` sebelum membaca bytecode; binary yang terpotong/korup gagal bersih dengan `DIAG_IO`.
   - Pada Windows, `--gui` menargetkan stub `zevqir_gui_stub.exe` (`-mwindows`) sehingga aplikasi `ZFrame` tidak memunculkan jendela CMD hitam di belakangnya.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, include/bundle.h, src/bundle.c`.
   - `Bagian 2/2: src/main.c, src/cli.c, tests/test_bundle.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir build examples/hello.zvk -o /tmp/hello_standalone
   [OK] Bundled /tmp/hello_standalone (bytecode + runtime)
   $ /tmp/hello_standalone
   Halo, Akmal Raditya Wijaya
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test
   bash tests/test_bundle.sh
   make windows
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Binary hasil bundle berjalan di direktori terpisah tanpa source `.zvk` maupun binary `zevqir`.
   - [ ] Trailer korup (CRC mismatch) ditolak rapi.
   - Commit: `feat(build): add standalone executable bundler with ZVBD trailer` | Tag: `v4.8.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.8.0` sesuai manifest file di `ROADMAP.md`. Pastikan CRC32 trailer dan bounds check diverifikasi sebelum memuat bytecode.

---

### `v4.9.0`: Optimasi Bytecode VM, Profiler (`zevqir profile`), `fmt --check` & `fix`

1. **Identitas Versi:** `v4.9.0` | Fase 15 | `[Planned]` | Dependensi: `v4.8.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: meningkatkan kecepatan eksekusi runtime VM, memudahkan pencarian bottleneck program `.zvk`, dan mengaudit seluruh permukaan keamanan baru (`ZFrame`, WS/TLS, FFI, bundler) sebelum `v5.0.0`.
   - In Scope: pass optimasi bytecode (constant folding, dead-branch elimination pada kondisi konstan, peephole `OP_POP` ganda), `zevqir profile <file.zvk>` (waktu & hit count per fungsi), `zevqir fmt --check` (untuk CI), `zevqir fix` (autofix aman lint sederhana seperti prefix `_` untuk unused var), corpus keamanan negatif v5.
   - Out of Scope: JIT native machine code, perubahan breaking sintaks.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `4.9.0` | 10 |
   | `src/bc_opt.c` | Baru | Constant folding, dead branch konstan, peephole optimizer `.zbc` | 240 |
   | `src/profiler.c` | Baru | Pencatat waktu inklusif/eksklusif per fungsi, laporan tabel ASCII | 180 |
   | `src/fix.c` | Baru | Autofix terbatas & deterministik (`fmt` + suppress `_unused`) | 200 |
   | `src/cli_dispatch.c` | Ubah | Tambah `profile`, `fmt --check`, `fix` | 275 |
   | `tests/test_security_v5.sh` | Baru | Negative corpus untuk `.zbc`, `ZVBD`, WS, multipart, FFI, `ZFrame` | 140 |
   | `tests/bench_v5.sh` | Baru | Benchmark nyata sebelum/sesudah `bc_opt.c` di WSL2 | 80 |
   | `Makefile` | Ubah | Daftarkan `src/bc_opt.c`, `src/profiler.c`, `src/fix.c` | 160 |

4. **Spesifikasi Teknis Mendalam:**
   - `bc_opt.c` tidak boleh mengubah semantik pembagian nol atau overflow `int64_t` (ekspresi berpotensi error tidak di-fold diam-diam).
   - `zevqir fmt --check` mengembalikan exit code `0` bila sudah rapi dan `1` bila butuh format ulang.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - `Bagian 1/2: include/version.h, src/bc_opt.c, src/profiler.c, src/fix.c`.
   - `Bagian 2/2: src/cli.c, tests/test_security_v5.sh, tests/bench_v5.sh, Makefile`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir fmt --check examples/hello.zvk
   [OK] formatting clean
   $ bash tests/test_security_v5.sh
   [OK] v5 security corpus: 0 crashes, 0 sanitizer errors
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/test_vm_parity.sh && bash tests/test_security_v5.sh
   bash tests/bench_v5.sh
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] Optimasi VM menjaga parity 100% dengan evaluator tree-walk (termasuk `1/0` tetap error runtime).
   - [ ] Seluruh corpus keamanan v5 lolos ASan/UBSan & Valgrind 0 leak.
   - Commit: `perf(vm,tooling): add bytecode optimizer, profiler, fmt --check, and fix` | Tag: `v4.9.0`.
9. **Handoff Prompt:**
   > Implementasikan Zevqir `v4.9.0` sesuai manifest file di `ROADMAP.md`. Pastikan `bc_opt.c` tidak pernah menyembunyikan pembagian nol atau overflow runtime.

---

### `v5.0.0`: Rilis Ekosistem Lengkap Zevqir (`Core + .zbc + Backend + ZFrame + Extensions + Bundler`)

1. **Identitas Versi:** `v5.0.0` | Fase 15 | `[Planned]` | Dependensi: `v4.9.0`.
2. **Tujuan & Batas Scope:**
   - Tujuan: mengunci rilis mayor **Zevqir `v5.0.0`** sebagai platform bahasa pemrograman serba guna (CLI/REPL, Backend HTTP/WS/TLS/SQLite, Desktop GUI `ZFrame`, Native FFI Extensions, DAP Debugger, Standalone App Bundler, serta Ekstensi Zed/VS Code/Neovim/Web Playground).
   - In Scope: sinkronisasi total semua dokumen (`README.md`, `CHANGELOG.md`, `docs/LANGUAGE_SPEC.md`, `docs/ZFRAME_GUIDE.md`, `docs/SECURITY.md`, `docs/EXTENSIONS_GUIDE.md`), verifikasi rilis penuh CI Windows + Linux + WASM, dan penutupan semua status `[Planned]` menjadi `[Done]`.
   - Out of Scope: perubahan fitur baru di luar yang sudah teruji pada `v4.9.0`.
3. **Manifest File & Anggaran LOC:**

   | Path File | Status | Tanggung Jawab Tunggal | Estimasi LOC |
   | :--- | :--- | :--- | :--- |
   | `include/version.h` | Ubah | Bump ke `5.0.0` | 10 |
   | `docs/LANGUAGE_SPEC.md` | Ubah | Spesifikasi penuh `v5.0.0` | 295 |
   | `docs/EXTENSIONS_GUIDE.md` | Baru | Panduan ekosistem ekstensi (Zed, VS Code, Neovim, Playground, Native FFI) | 220 |
   | `docs/SECURITY.md` | Ubah | Threat model & checklist akhir v5 (FFI opt-in, TLS, WS, `ZVBD`, GUI) | 200 |
   | `README.md` | Ubah | Landing doc ringkas lengkap untuk CLI, Backend, `ZFrame`, Installer, & Playground | 220 |
   | `CHANGELOG.md` | Ubah | Rekap rilis lengkap `v4.1.0` sampai `v5.0.0` | 140 |
   | `tests/run_all_v5.sh` | Baru | Orkestrasi seluruh suite unit, E2E, parity, LSP, DAP, GUI, thread, bundle, security | 120 |
   | `.github/workflows/release.yml` | Ubah | Job Linux + Windows installer + WASM playground + `.vsix` + `SHA256SUMS.txt` | 175 |

4. **Spesifikasi Teknis Mendalam:**
   - Seluruh angka benchmark, ukuran binary, dan hasil uji wajib disalin dari eksekusi nyata di mesin/CI.
   - Nol bug regresi dari `v0.1.0` sampai `v4.9.0`.
5. **Deliverable Kode Lengkap (Anti-Truncate Checklist):**
   - Seluruh 8 file manifest lengkap dan terverifikasi; tidak ada kode eksperimen baru di tag `v5.0.0`.
6. **Contoh Program `.zvk` & Transkrip Terminal Eksak:**
   ```text
   $ ./build/zevqir --version
   Zevqir v5.0.0
   $ bash tests/run_all_v5.sh
   [OK] ALL V5 RELEASE SUITES PASSED (0 crashes, 0 leaks, 0 sanitizer errors)
   ```
7. **Perintah Build, Pengujian & Verifikasi:**
   ```bash
   cd ~/my-lang && make clean && make && make test && make e2e
   bash tests/run_all_v5.sh
   make gui && make windows && make wasm
   ```
8. **Definition of Done (DoD) & Git Hygiene:**
   - [ ] `bash tests/run_all_v5.sh` lulus penuh di Linux & sanitizer (ASan/UBSan/TSan/Valgrind).
   - [ ] Artifact GitHub Releases `v5.0.0` lengkap: `zevqir-5.0.0-setup.exe`, `zevqir-5.0.0-linux-x86_64.tar.gz`, `zevqir-vscode-5.0.0.vsix`, `zevqir-playground-5.0.0.tar.gz`, dan `SHA256SUMS.txt`.
   - [ ] Semua dokumentasi sinkron dengan `Zevqir v5.0.0`.
   - Commit: `release: Zevqir v5.0.0 complete runtime, ZFrame GUI, and extension ecosystem` | Tag: `v5.0.0`.
9. **Handoff Prompt:**
   > Finalisasi rilis `v5.0.0` sesuai manifest file di `ROADMAP.md`. Sinkronkan seluruh dokumentasi dan jalankan `tests/run_all_v5.sh` tanpa mengarang hasil uji.
