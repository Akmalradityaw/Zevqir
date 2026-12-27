# Zevqir Security & Resource Limits (`v3.0.0`)

Dokumen ini mencatat batas resource defensif dan mekanisme validasi input yang aktif pada runtime Zevqir `v3.0.0`.

---

## 1. Alur Validasi Batas Input

```mermaid
flowchart TD
  IN1["Input File .zvk / .zbc"] --> V1["Cek ukuran <= 16 MiB / 32 MiB"]
  V1 --> V2["Cek magic ZVBC + CRC32 + arity VM"]

  IN2["HTTP Request Masuk"] --> H1["Cek header <= 16 KiB & <= 64 header"]
  H1 --> H2["Cek max_conns <= 256 (503) & idle 5s"]
  H2 --> H3["Validasi Content-Length <= 4 MiB & JSON"]

  IN3["HTTP Client Keluar"] --> C1["Tolak https:// & cek CRLF URL"]
  C1 --> C2["Timeout socket 10s + send_all()"]

  IN4["Package Manager (pkg)"] --> P1["Nama paket [a-zA-Z0-9_-]"]
  P1 --> P2["Tolak kutip / CR / LF pada --path"]
```

---

## 2. Tabel Batas Resource Defensif

| Batas | Nilai | Konstanta / Lokasi Aktual |
| :--- | :--- | :--- |
| Ukuran file `.zvk` / `fs_read` | `16 MiB` | `ZEVQIR_MAX_FILE_BYTES` (`include/file_loader.h`) |
| Ukuran file / bytecode `.zbc` | `32 MiB` | `ZEVQIR_ZBC_MAX_CODE` (`include/bytecode.h`) |
| Kedalaman nesting parser | `128` | `ZEVQIR_MAX_PARSE_DEPTH` (`include/parser.h`) |
| Kedalaman call stack tree-walk | `256` | `ZEVQIR_MAX_CALL_DEPTH` (`include/eval.h`) |
| Kedalaman stack / frame / try VM | `2048` / `512` / `128` | `VM_MAX_STACK`, `VM_MAX_FRAMES`, `VM_MAX_TRY` (`src/vm.c`) |
| Kedalaman nesting JSON | `64` | `ZEVQIR_MAX_JSON_DEPTH` (`include/json.h`) |
| Panjang buffer path diagnostik | `256 byte` | `Diagnostic.file[256]` (`include/diag.h`) |
| Panjang pesan diagnostik | `256 byte` | `Diagnostic.message[256]` (`include/diag.h`) |
| Ukuran total header HTTP server | `16 KiB` | `ZEVQIR_HTTP_MAX_HEADER` (`include/http.h`) |
| Jumlah header HTTP per request | `64` | `ZEVQIR_HTTP_MAX_HEADERS` (`include/http.h`) |
| Ukuran body HTTP server & client | `4 MiB` | `ZEVQIR_HTTP_MAX_BODY` (`include/http.h`) |
| Koneksi simultan HTTP server | `256` (lebih -> `503`) | `ZEVQIR_HTTP_MAX_CONNS` (`include/http.h`) |
| Idle timeout HTTP server | `5000 ms` | `ZEVQIR_HTTP_IDLE_MS` (`include/http.h`) |
| Timeout HTTP client (`recv`/`send`) | `10 detik` | `set_sock_timeout(fd, 10)` (`src/http_client.c`) |
| Panjang pola & step budget regex | `128` / `100000` | `builtin_match_call()` (`src/builtins_match.c`) |
| Batas langkah eksekusi | Opsional (`--max-steps <N>`) | `src/cli_dispatch.c`, `src/eval.c` |

---

## 3. Mitigasi Keamanan yang Aktif

### HTTP Server & Event Loop
- Endpoint `/_debug` **mati (`404`)** secara default dan hanya aktif bila flag `--debug` diberikan di CLI.
- `http_header_is_safe()` menolak key/value header respons yang mengandung `\r` atau `\n` (pencegahan CRLF header injection).
- `Content-Length` negatif, non-numerik, atau melebihi `4 MiB` ditolak dengan status `400` / `413`.
- Request `Content-Type: application/json` dengan JSON tidak valid ditolak dengan `400` sebelum masuk handler `.zvk`.
- Saat jumlah koneksi aktif mencapai `ZEVQIR_HTTP_MAX_CONNS` (`256`), server membalas `503 Service Unavailable` dan menutup socket.
- `SIGPIPE` diabaikan di Linux agar klien yang memutus koneksi tidak mematikan server; `SIGINT`/`SIGTERM` menutup socket dan membebaskan memori.

### HTTP Client (`http_get` / `http_post`)
- `parse_http_url()` memanggil `http_header_is_safe(url)` untuk menolak karakter CRLF sebelum menyusun header `Host:` atau request line.
- Timeout `SO_RCVTIMEO` dan `SO_SNDTIMEO` disetel ke `10` detik agar socket tidak menggantung tanpa batas.
- Pengiriman header dan body memakai loop `send_all()` agar partial send tidak memotong request.
- Skema `https://` ditolak secara eksplisit (`DIAG_IO`) hingga dukungan TLS opsional dijadwalkan pada `v4.6.0`.

### Bytecode `.zbc` & VM
- Header `.zbc` (`28` byte) diverifikasi magic `"ZVBC"`, versi format `1`, batas ukuran `32 MiB`, dan checksum CRC32 payload sebelum dieksekusi.
- `OP_CALL_NAME` pada `src/vm.c` memvalidasi jumlah argumen (arity) terhadap definisi fungsi global dan mengembalikan `DIAG_TYPE` jika tidak cocok.

### Pattern Matching, Diagnostik & CLI JSON
- `str_match()` memakai algoritma glob iteratif waktu linear untuk menghindari backtracking.
- `regex_match()` membatasi panjang pola maksimal `128` karakter dan memakai budget langkah `100000` untuk menghentikan backtracking patologis (anti-ReDoS).
- `Diagnostic.file` disimpan sebagai buffer tetap `char file[256]` (disalin aman oleh `diag_set()`) sehingga tidak memicu `heap-use-after-free` saat string sumber dibebaskan.
- Output `zevqir check --json` di `src/main.c` men-escape seluruh path dan pesan memakai `json_escape_str()`.

### Package Manager (`zevqir.toml`)
- `pkg_name_is_valid()` membatasi nama proyek/paket ke karakter aman `[a-zA-Z0-9_-]` untuk mencegah path traversal (mis. `../evil`).
- `pkg_cmd_add()` menolak karakter `"`, `\r`, dan `\n` pada argumen `--path` untuk mencegah injeksi sintaks TOML atau baris baru ke `zevqir.toml` dan `zevqir.lock`.

### SQLite Opsional (`WITH_SQLITE=1`)
- `db_exec` dan `db_query` di `src/builtins_db.c` dirancang memakai `sqlite3_prepare_v2` dengan bind parameter (bukan interpolasi string SQL) ketika dikompilasi dengan `-DZEVQIR_WITH_SQLITE`.
- Pada build default (`WITH_SQLITE=0`), pemanggilan `db_*` mengembalikan error yang jelas tanpa menautkan `libsqlite3`.

---

## 4. Verifikasi Artefak Rilis & Batasan Saat Ini

- Workflow `.github/workflows/release.yml` menghasilkan `SHA256SUMS.txt` untuk memverifikasi tarball Linux dan installer Windows.
- Installer Windows (`zevqir-3.0.0-setup.exe`) **belum memakai code signing**, sehingga Windows SmartScreen dapat menampilkan peringatan publisher tidak dikenal. Selalu cocokkan hash `Get-FileHash` dengan `SHA256SUMS.txt` sebelum menginstal.
- **Belum ada TLS/HTTPS native** pada `v3.0.0`. Untuk ekspos server HTTP ke internet publik, tempatkan Zevqir di belakang reverse proxy seperti Nginx atau Caddy.
