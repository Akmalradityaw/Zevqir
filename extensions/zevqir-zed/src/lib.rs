use zed_extension_api::{self as zed, Result};

struct ZevqirExtension;

impl zed::Extension for ZevqirExtension {
    fn new() -> Self {
        Self
    }

    fn language_server_command(
        &mut self,
        _language_server_id: &zed::LanguageServerId,
        worktree: &zed::Worktree,
    ) -> Result<zed::Command> {
        let path = worktree
            .which("zevqir")
            .or_else(|| worktree.which("zevqir.exe"))
            .ok_or_else(|| {
                "zevqir binary not found on PATH. Install Zevqir from GitHub Releases.".to_string()
            })?;
        Ok(zed::Command {
            command: path,
            args: vec!["lsp".to_string()],
            env: Default::default(),
        })
    }
}

zed::register_extension!(ZevqirExtension);
