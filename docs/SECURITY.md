# Zevqir Security & Resource Limits

Daftar batas defensif yang aktif di runtime Zevqir `v2.0.0`:

| Batas | Nilai | Lokasi |
| :--- | :--- | :--- |
| Ukuran file `.zvk` / `fs_read` | `16 MiB` | `include/file_loader.h` (`ZEVQIR_MAX_FILE_BYTES`) |
| Kedalaman nesting parser | `128` | `include/parser.h` (`ZEVQIR_MAX_PARSE_DEPTH`) |
| Kedalaman call stack fungsi | `256` | `include/eval.h` (`ZEVQIR_MAX_CALL_DEPTH`) |
| Kedalaman nesting JSON | `64` | `include/json.h` (`ZEVQIR_MAX_JSON_DEPTH`) |
| Ukuran header HTTP/1.1 | `16 KiB` | `include/http.h` (`ZEVQIR_HTTP_MAX_HEADER`) |
| Ukuran body HTTP/1.1 | `4 MiB` | `include/http.h` (`ZEVQIR_HTTP_MAX_BODY`) |
| Guard langkah eksekusi | Opsional (`--max-steps <N>`) | `src/cli.c`, `src/eval.c` |

## Perilaku Keamanan Bawaan

- Endpoint `/_debug` **mati** (`404`) secara default dan hanya aktif bila `--debug` diberikan di CLI.
- `http_header_is_safe()` menolak nilai header yang mengandung `\r` atau `\n` (CRLF injection).
- `Content-Length` negatif, non-numerik, atau melebihi `4 MiB` ditolak (`400` / `413`).
- `Content-Type: application/json` dengan body tidak valid ditolak (`400`) sebelum masuk handler `.zvk`.
- `SIGPIPE` diabaikan agar putusnya koneksi klien tidak mematikan server; `SIGINT`/`SIGTERM` menutup socket dan membebaskan seluruh memori.
- Belum ada TLS/HTTPS native; untuk ekspos publik, letakkan di belakang reverse proxy (Nginx/Caddy).
