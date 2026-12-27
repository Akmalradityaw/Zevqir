# Zevqir Language Specification (`v3.0.0`)

- **Ekstensi file:** `.zvk` (source), `.zbc` (bytecode terkompilasi)
- **Runtime:** C11 (`-std=c11 -Wall -Wextra -Werror -pedantic`)
- **Platform:** Linux / WSL2 Debian 13 (`clang`, POSIX / `epoll`) dan Windows Native `x86_64` (`x86_64-w64-mingw32-gcc -static`, Winsock2 / `WSAPoll`)

---

## 1. Pipeline Kompilasi & Eksekusi

```mermaid
flowchart LR
  A["Source .zvk"] --> B["Lexer (line:col)"]
  B --> C["Parser (AST)"]
  C --> D["Linter (lint.c)"]
  C --> E["Tree-Walk Evaluator"]
  C --> F["Bytecode Compiler"]
  F --> G["File .zbc (28B Header + CRC32)"]
  G --> H["Stack VM (vm.c)"]
```

---

## 2. Aturan Leksikal

- **Komentar:** `// baris`, `/// doc comment` (diekstrak oleh `zevqir doc`), dan `/* blok */`.
- **Literal:**
  - `int`: bilangan bulat 64-bit signed (`int64_t`).
  - `float`: bilangan pecahan IEEE-754 64-bit (`double`), wajib memiliki digit setelah titik desimal.
  - `string`: teks dalam `"..."` dengan escape `\n`, `\r`, `\t`, `\\`, `\"`, `\'`, `\0`.
  - `char`: karakter tunggal dalam `'a'` atau escape sequence.
  - `bool`: `true` atau `false`.
  - `null`: nilai kosong.
- **Identifier:** `(ALPHA | "_") { ALNUM | "_" }`.

---

## 3. Grammar Ringkas (EBNF)

```ebnf
program        = { stmt } EOF ;
stmt           = var_decl | fn_decl | struct_decl | import_stmt | block
               | if_stmt | switch_stmt | while_stmt | do_while_stmt | for_stmt
               | try_stmt | throw_stmt | return_stmt | break_stmt | continue_stmt
               | expr_stmt ;
var_decl       = ( "let" | "const" ) IDENT [ ":" type ] "=" expr ";" ;
fn_decl        = "fn" IDENT "(" [ param { "," param } ] ")" [ "->" type ] block ;
fn_expr        = "fn" "(" [ param { "," param } ] ")" [ "->" type ] block ;
struct_decl    = "struct" IDENT "{" { field_decl | fn_decl } "}" ;
import_stmt    = "import" STRING_LIT ";" ;
block          = "{" { stmt } "}" ;
if_stmt        = "if" "(" expr ")" stmt [ "else" stmt ] ;
switch_stmt    = "switch" "(" expr ")" "{" { "case" expr ":" { stmt } } [ "default" ":" { stmt } ] "}" ;
while_stmt     = "while" "(" expr ")" stmt ;
do_while_stmt  = "do" stmt "while" "(" expr ")" ";" ;
for_stmt       = "for" "(" [ var_decl | expr ";" | ";" ] [ expr ] ";" [ expr ] ")" stmt ;
try_stmt       = "try" block [ "catch" "(" IDENT ")" block ] [ "finally" block ] ;
throw_stmt     = "throw" expr ";" ;
return_stmt    = "return" [ expr ] ";" ;
expr           = assign ;
```

---

## 4. Sistem Tipe Data

| Tipe | Representasi C11 / Perilaku | Contoh |
| :--- | :--- | :--- |
| `int` | `int64_t` | `42`, `-7` |
| `float` | `double` | `3.14`, `0.5` |
| `bool` | `int` (`0` / `1`) | `true`, `false` |
| `char` | `char` | `'A'`, `'\n'` |
| `string` | Heap string terkelola panjangnya | `"zevqir"` |
| `null` | Penanda nilai kosong | `null` |
| `void` | Khusus tipe kembalian fungsi tanpa nilai | `fn log() -> void {}` |
| `func` | `ZClosure` (`TYPE_FUNC`) untuk fungsi & anonymous closure | `fn(x: int) -> int { return x + 1; }` |
| `array` | Dinamis (`ZArray`), mendukung indexing & mutasi `a[i] = v` | `[1, 2, 3]` |
| `map` | Pasangan key string -> value (`ZMap`) | `{"ok": true}` |
| `struct` | Instance bertipe dengan field dan method `self` | `User { name: "Adi" }` |

Aturan utama:

- Kondisi `if`, `while`, `do-while`, `for`, ternary `?:`, serta operator `&&`, `||`, `!` wajib bertipe `bool`.
- `switch` hanya menerima `int`, `char`, `string`, atau `bool`; setiap `case` non-kosong wajib berakhir `break`, `return`, `throw`, atau `continue`. Duplicate case ditolak saat evaluasi/validasi.
- Variabel `const` tidak dapat diubah setelah inisialisasi.
- Konversi tipe bersifat eksplisit menggunakan `expr as <type>` atau `to_int`/`to_float`/`to_string`.

---

## 5. Anonymous Function & Lexical Closure (`TYPE_FUNC`)

Zevqir mendukung fungsi anonim sebagai nilai kelas satu (`fn_expr`) dan penangkapan variabel lokal yang bersifat mutable menggunakan sel refcounted `ZCell`:

```text
fn make_counter() -> func {
  let n: int = 0;
  return fn() -> int {
    n = n + 1;
    return n;
  };
}

let c = make_counter();
println(c(), c(), c()); // 1 2 3
```

- Pada **tree-walk evaluator**, variabel lokal yang ditangkap disimpan di dalam `ZCell` (`include/closure.h`) sehingga mutasi tetap terlihat setelah fungsi pembuat selesai.
- Pada **bytecode VM (`.zbc`)**, compiler menghasilkan `OP_CLOSURE` beserta deskriptor upvalue `BcUpvalDesc { is_local, index }`, dan `OP_CLOSE_UPVAL` memindahkan nilai lokal ke heap saat scope ditutup.

---

## 6. Resolusi Modul & Package Import (`import "pkg:<name>"`)

Statement `import` mendukung dua bentuk:

1. **Path relatif:** `import "helper.zvk";` (relatif terhadap file pengimpor, dengan cache modul dan deteksi circular import).
2. **Paket lokal:** `import "pkg:mathx";` yang dibaca dari `zevqir.toml` di direktori proyek (atau satu level di atas `src/`) dan diselesaikan ke `<dep_path>/lib.zvk`.

Contoh `zevqir.toml`:

```toml
[package]
name = "demo_app"
version = "0.1.0"
entry = "src/main.zvk"

[dependencies]
mathx = { path = "../mathx" }
```

Lockfile `zevqir.lock` disinkronkan oleh `zevqir add <name> --path <dir>` atau `zevqir install`. Dukungan `--git` belum tersedia pada `v3.0.0`.

---

## 7. Format Biner Bytecode `.zbc`

File `.zbc` memakai urutan byte **little-endian**. Konstanta format didefinisikan di `include/bytecode.h` dan diserialisasi di `src/bc_serial.c`.

| Offset (Byte) | Ukuran | Field | Nilai / Keterangan |
| :--- | :--- | :--- | :--- |
| `0..3` | `4` | `magic` | `"ZVBC"` (`ZEVQIR_ZBC_MAGIC`) |
| `4..5` | `2` | `format_version` | `1` (`ZEVQIR_ZBC_VERSION`) |
| `6..7` | `2` | `flags` | `0` (dicadangkan) |
| `8..11` | `4` | `const_count` | Jumlah entri pada constant pool |
| `12..15` | `4` | `entry_code_len` | `funcs[0].code_len` (script utama) |
| `16..19` | `4` | `file_count` | Jumlah entri tabel nama file sumber |
| `20..23` | `4` | `entry_line_runs` | `funcs[0].line_len` (jumlah run RLE) |
| `24..27` | `4` | `crc32` | CRC32 dari seluruh payload mulai byte `28` sampai EOF |

Total header: **28 byte** (`ZEVQIR_ZBC_HEADER_SIZE = 28U`). Payload setelah offset `28` berisi secara berurutan:

1. **File Table:** `file_count` entri (`uint32 len`, `bytes[len]`).
2. **Constant Pool:** `const_count` entri (`uint8 kind`, nilai biner sesuai tipe).
3. **Function Table:** `uint32 func_count`, lalu tiap fungsi berisi `name`, `arity`, `upval_count`, array `BcUpvalDesc { is_local, index }`, bytecode `code[code_len]`, serta tabel baris RLE `BcLineRun { uint32 ip_end, uint16 line, uint16 file_idx }`.

Parity terverifikasi `20/20` antara tree-walk, `--vm`, dan `.zbc` melalui `tests/test_vm_parity.sh` (termasuk mutable closure, `try { return; } finally`, uncaught `throw` + `finally`, pemeriksaan arity `OP_CALL_NAME`, serta penolakan file `.zbc` rusak).

---

## 8. Daftar Lengkap Built-in Functions (58 Fungsi)

Default build memuat **54** fungsi built-in; flag `WITH_SQLITE=1` menambahkan **4** fungsi `db_*`.

| Kategori | Fungsi Built-in | Modul C11 |
| :--- | :--- | :--- |
| Terminal I/O (3) | `print(...)`, `println(...)`, `assert(cond[, msg])` | `src/builtins_io.c` |
| Input `stdin` (4) | `readLine([prompt])`, `readInt([prompt])`, `readFloat([prompt])`, `readBool([prompt])` | `src/builtins_stdin.c` |
| Koleksi (6) | `len(x)`, `push(arr, v)`, `pop(arr)`, `has(map, k)`, `keys(map)`, `remove(map, k)` | `src/builtins_std.c` |
| String (6) | `str_len(s)`, `str_upper(s)`, `str_lower(s)`, `str_trim(s)`, `str_contains(s, sub)`, `str_split(s, delim)` | `src/builtins_std.c` |
| Matematika (5) | `math_abs(x)`, `math_sqrt(x)`, `math_pow(a, b)`, `math_floor(x)`, `math_ceil(x)` | `src/builtins_std.c` |
| Konversi (3) | `to_string(v)`, `to_int(v)`, `to_float(v)` | `src/builtins_std.c` |
| JSON & `.env` (4) | `json_parse(s)`, `json_stringify(v)`, `env_load(path)`, `env_get(key[, fallback])` | `src/builtins_std.c` |
| File & Direktori (7) | `fs_read(p)`, `fs_write(p, s)`, `fs_append(p, s)`, `fs_exists(p)`, `fs_mkdir(p)`, `fs_remove(p)`, `fs_list(dir)` | `src/builtins_fs.c` |
| Waktu & Tanggal (3) | `time_now_ms()`, `time_sleep_ms(ms)`, `date_format(ms, fmt)` | `src/builtins_time.c` |
| Path & OS (5) | `os_platform()`, `path_join(a, b)`, `path_dir(p)`, `path_base(p)`, `path_ext(p)` | `src/builtins_path.c` |
| Pattern Matching (2) | `str_match(text, glob_pat)`, `regex_match(text, rx_pat)` | `src/builtins_match.c` |
| HTTP Server (4) | `http_route(method, path, handler)`, `http_use(phase, handler)`, `http_cors(origin)`, `http_serve(port)` | `src/builtins_http.c` |
| HTTP Client (2) | `http_get(url)`, `http_post(url, body[, content_type])` | `src/http_client.c` |
| SQLite Opsional (4) | `db_open(path)`, `db_exec(conn, sql, params)`, `db_query(conn, sql, params)`, `db_close(conn)` | `src/builtins_db.c` (`WITH_SQLITE=1`) |

Catatan `regex_match`: mendukung subset `^`, `$`, `.`, `*`, `\d`, `\w`, dan escape literal dengan batas panjang pola `128` karakter dan step budget `100000`.

---

## 9. Exit Codes

| Kode | Konstanta / Asal | Arti |
| :--- | :--- | :--- |
| `0` | `EXIT_OK` | Eksekusi berhasil |
| `1` | `main.c` (`test` / `check --deny-warnings`) | Kegagalan test case atau lint warning saat `--deny-warnings` aktif |
| `2` | `EXIT_USAGE` | Argumen atau flag CLI tidak valid |
| `3` | `EXIT_IO` | Kesalahan baca/tulis file, `.zbc` tidak valid, atau error `pkg`/I/O |
| `4` | `EXIT_SYNTAX` | Kesalahan leksikal atau sintaks |
| `5` | `EXIT_TYPE` | Kesalahan tipe atau arity |
| `6` | `EXIT_RUNTIME` | Kesalahan runtime (pembagian nol, uncaught `throw`, `--max-steps` tercapai) |
