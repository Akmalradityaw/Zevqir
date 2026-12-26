# Zevqir Extension Next Plan (Deferred Items)

Daftar item lanjutan yang sengaja ditunda dari paket ekstensi saat ini:

1. **`redactions.scm` (Zed Collaboration Masking)**
   - Menandai literal sensitif (mis. argumen `env_get`, string token/password) dengan capture `@redact` saat kolaborasi/screen-share di Zed.
   - Syarat: grammar `tree-sitter-zevqir` perlu membedakan node `var_decl` dan `call_expr` argumen.

2. **DAP Debugger (`zevqir debug`)**
   - Menambahkan protokol Debug Adapter (breakpoint, step over/into, inspect stack frame & local `Env`).
   - Dikerjakan setelah `zevqir lsp` dan bytecode VM stabil dipakai harian.

3. **Zed WASM LSP Host Adapter (`src/lib.rs`)**
   - Membungkus binary `zevqir lsp` ke dalam extension Rust `cdylib` (`zed_extension_api`) sehingga Zed bisa menjalankan `zevqir lsp` otomatis dari `extension.toml` `[language_servers.zevqir]`.

4. **Publish ke Marketplace (Zed & VS Code)**
   - Pindahkan `extensions/zevqir-zed/grammars/zevqir` ke repo GitHub publik `tree-sitter-zevqir`.
   - Ganti `repository = "file:///..."` di `extension.toml` ke URL GitHub + tag/commit publik.
   - Kirim PR opsional `.zvk` -> `zevqir.svg` ke `zed-extensions/material-icon-theme` agar ikon tidak perlu di-patch lokal.
   - Paketkan `extensions/zevqir-vscode/` dengan `vsce package` setelah sintaks `v2.x` stabil.
