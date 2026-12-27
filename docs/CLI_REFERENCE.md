# Referensi CLI Zevqir (`v3.0.0`)

Seluruh perintah dan flag di bawah diaudit langsung dari `src/cli.c`, `src/cli_dispatch.c`, dan `src/main.c`.

## Pola Umum

```text
zevqir <command> [options]
```

Menjalankan `zevqir` tanpa argumen langsung membuka mode REPL interaktif (sama dengan `zevqir repl`).

---

## Tabel Subcommand

| Perintah | Sintaks | Fungsi |
| :--- | :--- | :--- |
| `run` | `zevqir run <file.zvk\|file.zbc> [options]` | Mengeksekusi source `.zvk` atau bytecode `.zbc` |
| `repl` | `zevqir repl` | Membuka sesi REPL interaktif (`.help`, `.vars`, `.type`, `.clear`, `.exit`) |
| `check` | `zevqir check <file.zvk> [--json] [--deny-warnings]` | Validasi sintaks dan linter statis tanpa mengeksekusi program |
| `test` | `zevqir test <file.zvk>` | Menjalankan seluruh fungsi `test_*` dan mencetak ringkasan lulus/gagal |
| `fmt` | `zevqir fmt <file.zvk\|->` | Memformat source `.zvk` (atau `stdin` jika `-`) ke `stdout` |
| `compile` | `zevqir compile <file.zvk> -o <out.zbc>` | Mengompilasi source `.zvk` menjadi bytecode biner `.zbc` |
| `doc` | `zevqir doc <file.zvk> [-o <out.md>]` | Menghasilkan dokumentasi Markdown dari komentar `///` |
| `init` | `zevqir init [name]` | Membuat folder proyek (`zevqir.toml` dan `src/main.zvk`; default `zevqir_app`) |
| `add` | `zevqir add <name> --path <dir>` | Menambahkan/memperbarui dependensi lokal di `zevqir.toml` dan `zevqir.lock` |
| `install` | `zevqir install` | Menyinkronkan daftar dependensi di `zevqir.toml` ke `zevqir.lock` |
| `pkg list` | `zevqir pkg list` | Menampilkan nama proyek, versi, dan daftar dependensi dari `zevqir.toml` |
| `lsp` | `zevqir lsp` | Menjalankan language server JSON-RPC v2 melalui `stdio` |

## Tabel Flag & Opsi

| Flag | Berlaku Pada | Efek |
| :--- | :--- | :--- |
| `--dump-tokens <file>` | Top-level | Mencetak seluruh token leksikal beserta posisi `line:col` |
| `--dump-ast <file>` | Top-level | Mencetak struktur pohon AST hasil parsing |
| `--debug` | `run` | Mengaktifkan endpoint HTTP `/_debug` (mati/`404` secara default) |
| `--vm` | `run` | Menjalankan source `.zvk` melalui stack-based bytecode VM |
| `--max-steps <N>` | `run` / `check` / `test` | Membatasi jumlah langkah eksekusi (`0` = tanpa batas) |
| `--json` | `check` | Mengeluarkan diagnostik error/warning dalam format JSON ter-escape |
| `--deny-warnings` | `check` | Mengembalikan exit code `1` bila ditemukan warning lint |
| `-o <path>` | `compile`, `doc` | Menentukan lokasi file output (`.zbc` atau `.md`) |
| `--path <dir>` | `add` | Menentukan direktori dependensi lokal (tolak karakter `"`, `\r`, `\n`) |
| `--version`, `-v` | Top-level | Mencetak `Zevqir v3.0.0` dan keluar dengan kode `0` |
| `--help`, `-h` | Top-level | Mencetak ringkasan penggunaan CLI dan keluar dengan kode `0` |

---

## Contoh Output Eksak (ASCII Murni)

### Versi

```text
$ zevqir --version
Zevqir v3.0.0
```

### Validasi & Lint (`check`)

```text
$ zevqir check examples/hello.zvk
[OK] examples/hello.zvk
```

Dengan `--json` pada file yang memiliki variabel tidak terpakai:

```text
$ zevqir check --json unused_sample.zvk
[{"severity":"warning","code":"LINT_UNUSED_VAR","file":"unused_sample.zvk","line":2,"col":5,"message":"unused variable 'tmp'"}]
```

### Test Runner (`test`)

```text
$ zevqir test tests/sample_suite.zvk
[OK]   test_arith
[OK]   test_strings
[OK]   test_collections
Summary: 3 passed, 0 failed
```

### Kompilasi Bytecode (`compile`)

```text
$ zevqir compile examples/hello.zvk -o build/hello.zbc
[OK] Compiled build/hello.zbc
```

### Package Manager (`init` / `add` / `pkg list` / `install`)

```text
$ zevqir init demo_app
[OK] Created demo_app/zevqir.toml and demo_app/src/main.zvk
$ cd demo_app && zevqir add mathx --path ../mathx
[OK] Added dependency 'mathx' -> zevqir.lock updated
$ zevqir pkg list
demo_app v0.1.0 (1 deps)
  mathx -> ../mathx
$ zevqir install
[OK] Installed 1 local dependencies (zevqir.lock synced)
```

### Format dari `stdin` (`fmt -`)

```bash
echo 'let x=1+2;println(x);' | zevqir fmt -
```

---

## Exit Codes

| Kode | Nama (`include/cli.h`) | Kondisi |
| :--- | :--- | :--- |
| `0` | `EXIT_OK` | Berhasil |
| `1` | (khusus `test` / `check --deny-warnings`) | Ada fungsi `test_*` gagal atau lint warning dengan `--deny-warnings` |
| `2` | `EXIT_USAGE` | Subcommand, argumen, atau flag CLI tidak valid |
| `3` | `EXIT_IO` | Gagal membaca/menulis file, `.zbc` korup, atau kegagalan operasi `pkg` |
| `4` | `EXIT_SYNTAX` | Error leksikal atau sintaks |
| `5` | `EXIT_TYPE` | Error tipe atau ketidakcocokan arity |
| `6` | `EXIT_RUNTIME` | Error runtime (pembagian nol, uncaught `throw`, batas `--max-steps`) |
