# Panduan Kontribusi Zevqir

Terima kasih telah membantu mengembangkan Zevqir (`.zvk`). Ikuti standar berikut agar perubahan tetap bersih, portabel lintas Linux/Windows, dan aman dari regresi memori.

---

## 1. Prasyarat Toolchain

- **Linux / WSL2 Debian 13 (utama):** `clang`, `make`, `python3`, `curl`, `git`.
- **Analisis memori:** `valgrind` (`sudo apt-get install valgrind`).
- **SQLite opsional:** `libsqlite3-dev` (hanya untuk menguji `WITH_SQLITE=1`).
- **Cross-compile Windows (opsional):** `x86_64-w64-mingw32-gcc` (`mingw-w64`).

## 2. Standar Kode & Aturan Repositori

1. **C11 Ketat:** seluruh perubahan wajib lolos tanpa warning dengan flag:
   ```text
   clang -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude
   ```
2. **Batas Modular `<= 300 LOC`:** jaga setiap file `.c` dan `.h` baru tetap di bawah atau sama dengan 300 baris. (8 file lama yang melebihi batas tercatat di [ARCHITECTURE.md](ARCHITECTURE.md#6-trade-off-desain--daftar-refactor--300-loc) untuk dipecah pada pra-`v3.1.0`.)
3. **ASCII Murni Tanpa Emoji:** seluruh output CLI, REPL, pesan diagnostik, log server, pesan commit, dan dokumentasi menggunakan penanda ASCII seperti `[OK]`, `[ERR]`, `[WARN]`, `->`, `|`.
4. **Portabilitas Windows:** kode yang menyentuh socket, path absolut, direktori, atau `stdio` binary wajib menjaga guard `#ifdef _WIN32`. Hindari menambahkan file `.c` uji coba sementara di `src/` karena job CI Windows mengompilasi semua `src/*.c` kecuali `http_loop_linux.c`.
5. **Zero-Dependency Core:** jangan menambahkan library eksternal wajib ke target `all` di `Makefile`. Fitur dengan dependency eksternal harus opsional di balik flag build (contoh: `WITH_SQLITE=1`).
6. **Keamanan Memori & Input:** periksa batas buffer, hindari dangling pointer di `Diagnostic`, pastikan setiap alokasi memiliki jalur `free` pada error path, dan validasi input eksternal (HTTP header, URL, `.zbc`, nama paket `pkg`).

## 3. Alur Branch & Commit (GitFlow + Conventional Commits)

- `main`: branch rilis stabil dan tag versi (`vX.Y.Z`).
- `develop`: branch integrasi fitur sebelum rilis.
- Branch kerja: gunakan prefix jelas (`feat/...`, `fix/...`, `perf/...`, `refactor/...`, `test/...`, `docs/...`, `chore/...`).
- Gunakan **Conventional Commits** (`feat(vm): ...`, `fix(diag): ...`, `docs: ...`) dengan body commit yang menjelaskan file yang berubah, alasan teknis, dan hasil verifikasi.
- Dilarang memakai `git add -A` atau `git add .` secara buta; selalu stage path secara eksplisit.

## 4. Hook `.git/hooks/pre-commit`

Hook pre-commit lokal menjalankan tiga pemeriksaan otomatis pada perubahan yang di-stage:

1. Menolak artefak direktori `build/` yang ikut ter-stage.
2. Menjalankan `git diff --cached --check` (bebas trailing whitespace dan conflict marker).
3. Menjalankan `make` jika ada perubahan pada file `*.c` atau `*.h`.

## 5. Matriks Pengujian Wajib Sebelum Merge

Jalankan perintah berikut di root repositori (`~/my-lang`):

```bash
# 1. Release build & unit/CLI tests
make clean && make && make test

# 2. End-to-end 12 suite
make e2e

# 3. Bytecode VM parity (20/20 + arity + corrupt .zbc)
bash tests/test_vm_parity.sh

# 4. Middleware, concurrency, stdlib, lint, pkg, HTTP client/doc, LSP v2
bash tests/test_http_mw.sh
bash tests/test_http_concurrent.sh
./build/zevqir test tests/test_stdlib_v24.zvk
bash tests/test_lint.sh
bash tests/test_pkg.sh
bash tests/test_v29.sh
python3 tests/test_lsp.py

# 5. Sanitasi memori (ASan + UBSan)
make debug
bash tests/test_e2e.sh
bash tests/test_vm_parity.sh
python3 tests/test_lsp.py

# 6. Valgrind 0 leak check
make valgrind

# 7. Cross-compile Windows standalone (bila MinGW-w64 terpasang)
make windows
```

Untuk perubahan yang memengaruhi HTTP server atau stability jangka panjang, jalankan pula:

```bash
bash tests/test_soak_v3.sh
```

## 6. Menambah Dokumentasi

- Setiap penambahan subcommand atau flag di `src/cli.c`/`src/cli_dispatch.c` wajib diikuti pembaruan [docs/CLI_REFERENCE.md](docs/CLI_REFERENCE.md) dan [README.md](README.md).
- Setiap penambahan built-in atau perubahan grammar wajib memperbarui [docs/LANGUAGE_SPEC.md](docs/LANGUAGE_SPEC.md).
- Setiap perubahan batas resource atau mitigasi keamanan wajib memperbarui [docs/SECURITY.md](docs/SECURITY.md).
