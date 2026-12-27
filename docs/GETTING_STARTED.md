# Panduan Memulai Zevqir (`v3.0.0`)

Panduan ini membawa Anda dari nol sampai menjalankan program `.zvk`, sesi REPL, input interaktif, server HTTP dengan middleware, bytecode `.zbc`, dan proyek lokal dengan `zevqir.toml`.

## Alur Belajar Singkat

```mermaid
flowchart LR
  S1["1. Instalasi"] --> S2["2. Cek --version"]
  S2 --> S3["3. hello.zvk"]
  S3 --> S4["4. REPL & stdin"]
  S4 --> S5["5. HTTP + Middleware"]
  S5 --> S6["6. Compile .zbc"]
  S6 --> S7["7. Proyek zevqir.toml"]
```

---

## Langkah 1: Instalasi

### Windows (`x86_64`)

1. Unduh `zevqir-3.0.0-setup.exe` dan `SHA256SUMS.txt` dari GitHub Releases.
2. (Disarankan) Verifikasi hash di PowerShell:
   ```powershell
   Get-FileHash .\zevqir-3.0.0-setup.exe -Algorithm SHA256
   ```
3. Jalankan `zevqir-3.0.0-setup.exe`. Installer menambahkan Zevqir ke `PATH`, memasang ikon `.zvk`, dan menambahkan menu klik kanan `Run with Zevqir`.

### Linux / WSL2 (`x86_64`)

```bash
sha256sum -c SHA256SUMS.txt --ignore-missing
tar -xzf zevqir-3.0.0-linux-x86_64.tar.gz
cd zevqir-3.0.0-linux-x86_64
./install.sh
```

Jika Anda ingin membangun langsung dari source di WSL2/Linux, jalankan `make clean && make && make test` di dalam repositori (lihat [README.md](../README.md#build-dari-source)).

## Langkah 2: Verifikasi Binary

Buka terminal baru lalu jalankan:

```bash
zevqir --version
```

Output yang diharapkan:

```text
Zevqir v3.0.0
```

## Langkah 3: Program Pertama (`hello.zvk`)

Buat file `hello.zvk`:

```text
let nama: string = "Dunia";
println("Halo,", nama);
```

Jalankan:

```bash
zevqir run hello.zvk
```

Output:

```text
Halo, Dunia
```

## Langkah 4: Mode REPL Interaktif

Jalankan tanpa argumen atau dengan subcommand `repl`:

```bash
zevqir repl
```

Contoh sesi:

```text
let a = 10
let b = a * 2 + 5
b
.type b
.vars
.clear
.exit
```

Perintah sesi yang tersedia: `.help`, `.vars`, `.type <nama>`, `.clear`, dan `.exit`. REPL juga mendukung blok multi-baris `{ ... }`.

## Langkah 5: Input Interaktif dari `stdin`

Buat file `sapa.zvk`:

```text
let nama: string = readLine("Nama: ");
let umur: int = readInt("Umur: ");
println("Halo", nama, "umur", umur);
```

Jalankan `zevqir run sapa.zvk`, lalu masukkan data di terminal. Lihat contoh lengkap dengan `switch`, `while`, dan `try`/`catch` di `examples/calculator_cli.zvk` serta `examples/bank_system.zvk`.

## Langkah 6: Server HTTP/1.1 dengan Middleware

Buat file `api_mini.zvk`:

```text
fn logger(req) -> map {
  println("REQ:", req["method"], req["path"]);
  return {};
}

fn health(req) -> map {
  return {"ok": true, "engine": "Zevqir", "version": "3.0.0"};
}

http_use("before", "logger");
http_route("GET", "/health", "health");
http_serve(18080);
```

Jalankan server di terminal pertama:

```bash
zevqir run api_mini.zvk
```

Uji dari terminal kedua:

```bash
curl -i http://127.0.0.1:18080/health
```

Tambahkan flag `--debug` saat menjalankan server jika Anda perlu mengaktifkan endpoint `/_debug`.

## Langkah 7: Kompilasi & Eksekusi Bytecode `.zbc`

```bash
zevqir compile hello.zvk -o hello.zbc
zevqir run hello.zbc
```

Anda juga bisa langsung menjalankan source lewat VM tanpa membuat file `.zbc`:

```bash
zevqir run hello.zvk --vm
```

## Langkah 8: Inisialisasi Proyek & Dependensi Lokal

```bash
zevqir init my_app
cd my_app
zevqir run src/main.zvk
```

Untuk menambahkan pustaka lokal yang memiliki file `lib.zvk`:

```bash
zevqir add mathx --path ../mathx
zevqir pkg list
zevqir install
```

Di dalam `src/main.zvk`, impor paket tersebut dengan `import "pkg:mathx";`.

---

## Troubleshooting

| Gejala | Penyebab Umum | Solusi |
| :--- | :--- | :--- |
| Windows SmartScreen menampilkan peringatan saat membuka installer | Installer `v3.0.0` belum memiliki code signing certificate | Pastikan hash `Get-FileHash` cocok dengan `SHA256SUMS.txt`, lalu pilih `More info` -> `Run anyway` |
| `zevqir` tidak ditemukan setelah install di Windows/Linux | Terminal masih memakai `PATH` lama sebelum instalasi | Tutup dan buka ulang terminal; di Linux tambahkan `export PATH="$HOME/.local/bin:$PATH"` jika dipasang ke `~/.local/bin` |
| Di PowerShell, `where zevqir` menampilkan output kosong | `where` adalah alias `Where-Object` di PowerShell | Gunakan `where.exe zevqir` |
| `http_get("https://...")` mengembalikan error `[IO]` | TLS/HTTPS belum tersedia di `v3.0.0` (direncanakan `v4.6.0`) | Gunakan `http://` untuk layanan internal atau taruh reverse proxy di depannya |
| `zevqir add` menolak `--path` atau nama paket | Nama mengandung karakter di luar `[a-zA-Z0-9_-]` atau path mengandung `"`, `\r`, `\n` | Gunakan nama paket alfanumerik/garis bawah/strip dan path bersih |

Langkah selanjutnya: pelajari semua perintah di [CLI_REFERENCE.md](CLI_REFERENCE.md) dan aturan bahasa lengkap di [LANGUAGE_SPEC.md](LANGUAGE_SPEC.md).
