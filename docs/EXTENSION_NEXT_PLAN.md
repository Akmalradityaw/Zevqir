# Status Ekstensi Editor Zevqir (Zed & VS Code)

Dokumen ini mencatat status aktual ekstensi editor Zevqir pasca-rilis `v3.0.0`, item yang perlu diselesaikan sebelum publikasi penuh, serta rencana jangka panjang `v4.x`.

## Tabel Status Item

| Item | Target | Status | Keterangan Faktual |
| :--- | :--- | :--- | :--- |
| Repo grammar publik `tree-sitter-zevqir` (`v0.1.0`) | Zed | `[Done]` | `https://github.com/Akmalradityaw/tree-sitter-zevqir` (`rev: bd402702a64868eeb31fec002f69b32c037f71ca`) |
| Scaffolding crate Rust WASM `extensions/zevqir-zed/{Cargo.toml,src/lib.rs}` | Zed | `[Done]` | Menjalankan `zevqir lsp` lewat `extension.toml` `[language_servers.zevqir]` |
| Draf `extensions/zevqir-zed/languages/zevqir/redactions.scm` | Zed | `[Done]` | Tersedia untuk masking literal `env_get` dan variabel sensitif |
| Sinkronisasi syntax, snippet, dan asosiasi `zevqir.toml` | VS Code | `[Done]` | `extensions/zevqir-vscode/syntaxes/zevqir.tmLanguage.json` & `package.json` |
| Pembuatan publisher VS Code Marketplace | VS Code | `[Done]` | Publisher ID: **`4Lyaya`** |
| Perbaikan field query `redactions.scm` | Zed | `[Needs Fix]` | Ubah `function:` menjadi `callee:` agar cocok dengan grammar `tree-sitter-zevqir` |
| Build WASM `extensions/zevqir-zed` | Zed | `[Needs Fix]` | Belum diuji dengan `cargo build --release --target wasm32-wasip1` |
| Kelengkapan metadata paket VS Code | VS Code | `[Ready to Publish]` | Tambahkan `README.md`, `LICENSE`, `icons/zevqir-128.png` (Marketplace menolak SVG), ubah `"publisher"` dari `"zevqir"` ke `"4Lyaya"`, serta tambahkan `"icon"` dan `"repository"` di `package.json` |
| Paket `.vsix` dan upload Marketplace | VS Code | `[Ready to Publish]` | Jalankan `npx @vscode/vsce package` lalu upload lewat tombol `+ New extension` |
| Keputusan visibilitas repo untuk PR `zed-industries/extensions` | Zed | `[Pending Decision]` | PR registry Zed mewajibkan repositori sumber publik yang dapat diakses langsung |
| DAP Debugger (`zevqir debug`) | Zed & VS Code | `[Deferred v4.x]` | Menunggu Fase 14 (`v4.1.0`) setelah refactor `300 LOC` dan fondasi breakpoint |
| CodeLens Run/Debug & Test Explorer UI | Zed & VS Code | `[Deferred v4.x]` | Direncanakan pada `v4.2.0` |
| Web Playground `.wasm` (Emscripten) | Web | `[Deferred v4.x]` | Direncanakan pada `v4.3.0` |
| Plugin Neovim (`zevqir.nvim`) | Neovim | `[Deferred v4.x]` | Direncanakan pada `v4.3.0` |
| PR ikon `.zvk` ke `zed-extensions/material-icon-theme` | Zed | `[Deferred v4.x]` | Opsional agar tidak memerlukan `scripts/install-zed-icon.ps1` lokal |

## Catatan Teknis Perbaikan Segera

### 1. Perbaikan `extensions/zevqir-zed/languages/zevqir/redactions.scm`

Saat ini baris `call_expr` di `redactions.scm` memakai nama field `function:`:

```scheme
((call_expr
  function: (identifier) @_fn
  arguments: (arg_list (string) @redact))
  (#eq? @_fn "env_get"))
```

Ganti `function:` menjadi `callee:` sesuai definisi grammar `tree-sitter-zevqir`, lalu verifikasi build crate Rust WASM:

```bash
rustup target add wasm32-wasip1
cargo build --release --target wasm32-wasip1 --manifest-path extensions/zevqir-zed/Cargo.toml
```

### 2. Checklist Publikasi `extensions/zevqir-vscode/`

1. Ubah `"publisher": "zevqir"` menjadi `"publisher": "4Lyaya"` di `extensions/zevqir-vscode/package.json`.
2. Tambahkan `"icon": "icons/zevqir-128.png"` dan field `"repository"`.
3. Sediakan file `extensions/zevqir-vscode/README.md`, `extensions/zevqir-vscode/LICENSE`, dan `extensions/zevqir-vscode/icons/zevqir-128.png` (PNG `128x128`, bukan SVG).
4. Kemas menjadi `.vsix` dan upload manual ke halaman Manage Publishers (`4Lyaya`) melalui **`+ New extension` -> `Visual Studio Code`**:
   ```bash
   cd ~/my-lang/extensions/zevqir-vscode
   npx @vscode/vsce package
   ```
5. Otomasi publikasi via Trusted Publishing atau PAT Azure DevOps dapat disiapkan belakangan jika rilis ekstensi sudah rutin.
