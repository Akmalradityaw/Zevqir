# Product Requirements Document (PRD) - Zevqir

- **Status:** Active (Baseline `v3.0.0`)
- **Produk:** Zevqir (ekstensi `.zvk`, bytecode `.zbc`)
- **Platform Target:** Linux / WSL2 (`x86_64`), Windows Native (`x86_64`)
- **Tautan Terkait:** [README.md](README.md), [ARCHITECTURE.md](ARCHITECTURE.md), [ROADMAP.md](ROADMAP.md), [docs/LANGUAGE_SPEC.md](docs/LANGUAGE_SPEC.md)

---

## 1. Masalah

Developer yang belajar atau membangun utilitas ringan dan API kecil sering dihadapkan pada dua ekstrem:

1. Bahasa sistem (C/C++) memiliki waktu iterasi lebih lambat dan menuntut manajemen memori manual di setiap program kecil.
2. Bahasa runtime terkelola (Java, Node.js, Python) membutuhkan instalasi runtime besar atau ekosistem tooling terpisah untuk menjalankan skrip, linting, testing, dan server HTTP.

Di sisi lain, membangun bahasa pemrograman dari nol memberikan pemahaman langsung mengenai lexer, parser, tipe, closure, bytecode VM, event loop jaringan non-blocking, dan LSP.

## 2. Visi Produk

Zevqir menyediakan satu binary statis berukuran kecil yang ditulis dalam C11 murni tanpa dependensi eksternal pada core runtime. Developer dapat menulis file `.zvk` bertipe jelas bergaya C/Java, menjalankannya di terminal atau REPL, mengompilasinya ke `.zbc`, menjalankan server HTTP/1.1 non-blocking, hingga (pada `v4.0`) membangun GUI desktop native `ZFrame`.

## 3. Target Pengguna (Personas)

| Persona | Kebutuhan Utama | Contoh Penggunaan |
| :--- | :--- | :--- |
| Pembelajar / Mahasiswa CS | Sintaks jelas mirip Java/C, input interaktif terminal, pesan error `line:col` yang mudah dibaca | Port latihan CLI (`examples/bank_system.zvk`, `calculator_cli.zvk`), eksplorasi AST (`--dump-ast`) |
| Developer Backend Ringan | REST API kecil dengan middleware, JSON bawaan, `.env`, dan binary tunggal tanpa runtime berat | `zevqir run api.zvk` di Linux (`epoll`) atau Windows (`WSAPoll`) |
| Kontributor Compiler / Systems | Kode C11 modular dengan `-Werror -pedantic`, ASan/UBSan, dan Valgrind bersih | Menambah opcode VM, aturan lint, atau backend `ZFrame` |

## 4. Proposisi Nilai Utama

1. **Zero-Dependency Core:** core default hanya memakai `libc`, `libm`, dan socket OS.
2. **All-in-One CLI:** `run`, `repl`, `compile`, `check`, `test`, `fmt`, `doc`, `init`, `add`, `install`, `pkg list`, dan `lsp` berada di satu executable.
3. **Portabilitas Langsung:** distribusi resmi tersedia dalam tarball Linux + `install.sh` dan installer GUI Windows Inno Setup (`-static`).
4. **Dual Backend Parity:** kode yang sama menghasilkan perilaku identik pada tree-walk evaluator dan bytecode VM `.zbc`.

## 5. Ruang Lingkup Rilis (`v1.0` -> `v5.0`)

| Rilis | Fokus Utama | Status |
| :--- | :--- | :--- |
| `v1.0.0` | Bahasa inti terminal: lexer, parser, tipe, REPL, kontrol alur, fungsi, koleksi, `try/catch`, module, file I/O, `struct`, JSON | `[Done]` |
| `v2.0.0` | HTTP/1.1 runtime `.zvk`, `.env`, `check`/`test`/`fmt`, VM subset, LSP v1, Windows port `v2.0.1` | `[Done]` |
| `v3.0.0` | Middleware `.zvk`, `epoll`/`WSAPoll`, full `.zbc` VM + mutable closure, stdlib produktivitas, linter `--json`, `pkg` lokal, LSP v2, HTTP client, SQLite opsional, `doc` | `[Done]` |
| `v4.0.0` | `ZFrame` desktop GUI (`headless`, Win32, GTK3): window, kontrol dasar, layout manager, `ZTable`, `ZCanvas`, `ZTheme`, port `bank_system_gui` | `[Planned]` |
| `v5.0.0` | Ekosistem lengkap: DAP debugger, ekstensi Zed/VS Code v2, Web Playground `.wasm`, konkurensi share-nothing, WS/TLS (mbedTLS), native FFI opt-in, bundler binary tunggal | `[Planned]` |

## 6. Non-Goals (Eksplisit)

Untuk menjaga fokus dan keamanan kode, Zevqir **sengaja tidak** mencakup:

- Menulis implementasi kriptografi TLS/HTTPS sendiri (dijadwalkan memakai mbedTLS opsional pada `v4.6.0`).
- JIT compiler atau garbage collector kompleks pada cabang `v3.x`.
- Registry paket publik terpusat sebelum format manifest dan lockfile lokal matang.
- Menjadikan SQLite atau GTK3 sebagai dependensi wajib pada build CLI default (`make`).
- Fitur `signatureHelp` setengah jadi di LSP (dihapus dari iklan kapabilitas hingga siap penuh).

## 7. Persyaratan Fungsional & Non-Fungsional

| ID | Kategori | Persyaratan | Prioritas | Status `v3.0.0` |
| :--- | :--- | :--- | :--- | :--- |
| FR-1 | Core Language | Mendukung tipe primitif (`int`, `float`, `bool`, `char`, `string`, `null`, `void`), `array`, `map`, `struct`, `func` (closure mutable), kontrol alur, dan `try`/`catch`/`finally` | Must | `[Done]` |
| FR-2 | Dual Engine | Tree-walk evaluator dan bytecode VM (`.zbc` 28-byte header + CRC32 + RLE line map) menghasilkan output identik pada 20 kasus parity | Must | `[Done]` |
| FR-3 | HTTP Runtime | Event loop non-blocking `epoll` (Linux) dan `WSAPoll` (Windows), middleware `before`/`after`, CORS, CRLF guard, idle timeout 5s, batas 256 koneksi (`503`) | Must | `[Done]` |
| FR-4 | Tooling | `repl`, `check --json --deny-warnings`, `test`, `fmt`, `doc`, `init`/`add`/`install`/`pkg list`, `lsp` JSON-RPC v2 | Must | `[Done]` |
| FR-5 | Distribusi | Binary Linux (`tar.gz` + `install.sh`) dan Windows (`setup.exe` `-static`) disertai `SHA256SUMS.txt` | Must | `[Done]` |
| FR-6 | SQLite Opsional | Query terparameterisasi melalui `WITH_SQLITE=1` tanpa mengotori build default | Should | Implemented (belum diuji build di env CI default) |
| NFR-1 | Build Hygiene | Lolos `clang -std=c11 -Wall -Wextra -Werror -pedantic` tanpa warning | Must | `[Done]` |
| NFR-2 | Memori | 0 error ASan/UBSan pada suite pengujian dan 0 leak Valgrind pada CLI, `hello.zvk`, dan LSP | Must | `[Done]` |
| NFR-3 | Modularitas | Setiap file sumber `<= 300 LOC` | Should | 8 file melebihi batas (dijadwalkan refactor pra-`v3.1.0`) |
| NFR-4 | Output Terminal | Seluruh output CLI, REPL, diagnostik, dan log memakai ASCII murni | Must | `[Done]` |

## 8. Metrik Keberhasilan & Kriteria Rilis

| Metrik | Target Rilis `v3.0.0` | Bukti Aktual |
| :--- | :--- | :--- |
| Unit & CLI test | 100% pass | `test_smoke` OK, `test_cli` `14/14` |
| E2E test suite | `12/12` pass | `make e2e` (`tests/test_e2e.sh`) pass |
| VM parity (tree-walk vs `--vm` vs `.zbc`) | `100%` match | `tests/test_vm_parity.sh` `20/20` + arity + corrupt `.zbc` |
| HTTP concurrency & middleware | `20/20` paralel dengan klien lambat terbuka | `test_http_mw.sh` & `test_http_concurrent.sh` pass |
| Sanitizer & Valgrind | `0` error ASan/UBSan, `0` leak Valgrind | Lolos di Linux WSL2 Debian 13 |
| Windows cross-compile | `0` warning `-static`, smoke test lulus | `zevqir.exe` ~432 KiB, `hello.zvk`, `sample_suite.zvk`, `.zbc`, HTTP `200` |
