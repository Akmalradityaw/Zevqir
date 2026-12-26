# Zevqir Language Specification (v2.0.0)

Ekstensi file: `.zvk`
Runtime: C11 (`clang -std=c11 -Wall -Wextra -Werror -pedantic`), WSL2 Debian 13.

## Lexical Rules

- Komentar: `// baris` dan `/* blok */`.
- Literal:
  - `int` (`int64_t`), `float` (`double`, wajib ada digit sesudah `.`).
  - `string` (`"..."`, escape `\n`, `\r`, `\t`, `\\`, `\"`, `\'`, `\0`).
  - `char` (`'a'`, 1 karakter atau escape).
  - `bool` (`true`, `false`), `null`.
- Identifier: `(ALPHA | "_") { ALNUM | "_" }`.

## Grammar Ringkas (EBNF)

```ebnf
program        = { stmt } EOF ;
stmt           = var_decl | fn_decl | struct_decl | import_stmt | block
               | if_stmt | switch_stmt | while_stmt | do_while_stmt | for_stmt
               | try_stmt | throw_stmt | return_stmt | break_stmt | continue_stmt
               | expr_stmt ;
var_decl       = ( "let" | "const" ) IDENT [ ":" type ] "=" expr ";" ;
fn_decl        = "fn" IDENT "(" [ param { "," param } ] ")" [ "->" type ] block ;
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

## Tipe Data & Aturan Ketat

- Tipe primitif: `int`, `float`, `bool`, `char`, `string`, `null`, `void`.
- Koleksi: `array` (`[...]`), `map` (`{"k": v}`), `struct` (`Nama { k: v }`).
- Kondisi `if`, `while`, `do-while`, `for`, ternary, dan operator `&&`/`||`/`!` wajib `bool`.
- `switch` hanya menerima `int`, `char`, `string`, `bool`; case non-kosong wajib berakhir `break`, `return`, `throw`, atau `continue`.
- Variabel `const` tidak dapat diubah sesudah deklarasi.
- Konversi tipe dilakukan eksplisit dengan `expr as <type>` atau `to_int`/`to_float`/`to_string`.

## Built-in Functions

- **Terminal I/O:** `print(...)`, `println(...)`, `assert(cond[, msg])`.
- **Input `stdin`:** `readLine([prompt])`, `readInt([prompt])`, `readFloat([prompt])`, `readBool([prompt])`.
- **Koleksi:** `len(x)`, `push(arr, v)`, `pop(arr)`, `has(map, k)`, `keys(map)`, `remove(map, k)`.
- **String & Math:** `str_len`, `str_upper`, `str_lower`, `str_trim`, `str_contains`, `str_split`, `math_abs`, `math_sqrt`, `math_pow`, `math_floor`, `math_ceil`.
- **Konversi:** `to_string`, `to_int`, `to_float`.
- **JSON & Config:** `json_parse(s)`, `json_stringify(v)`, `env_load(path)`, `env_get(key[, fallback])`.
- **File I/O:** `fs_read(path)`, `fs_write(path, content)`, `fs_append(path, content)`, `fs_exists(path)`.
- **HTTP Server:** `http_route(method, path, handler_name)`, `http_serve(port)`.

## Exit Codes

- `0`: sukses (`EXIT_OK`)
- `1`: kegagalan test runner (`zevqir test`)
- `2`: kesalahan argumen CLI (`EXIT_USAGE`)
- `3`: kesalahan I/O / file (`EXIT_IO`)
- `4`: kesalahan sintaks / leksikal (`EXIT_SYNTAX`)
- `5`: kesalahan tipe (`EXIT_TYPE`)
- `6`: kesalahan runtime (`EXIT_RUNTIME`)
