param(
    [string]$IconSrc = (Join-Path $PSScriptRoot "..\assets\zevqir-icon.svg"),
    [string]$ExtDir  = (Join-Path $env:LOCALAPPDATA "Zed\extensions\installed\material-icon-theme")
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $IconSrc)) {
    throw "Icon source not found: $IconSrc"
}
if (-not (Test-Path $ExtDir)) {
    throw "Zed Material Icon Theme extension not found: $ExtDir"
}

$iconDst = Join-Path $ExtDir "icons\zevqir.svg"
$jsonPath = Join-Path $ExtDir "icon_themes\material-icon-theme.json"

Copy-Item -Path $IconSrc -Destination $iconDst -Force

$text = [System.IO.File]::ReadAllText($jsonPath, [System.Text.Encoding]::UTF8)
$nl = if ($text.Contains("`r`n")) { "`r`n" } else { "`n" }

$changed = $false
if ($text -notmatch '"zevqir"\s*:') {
    $needle = "`"file_icons`": {$nl"
    if (-not $text.Contains($needle)) {
        throw "Could not find file_icons block in $jsonPath"
    }
    $repl = "`"file_icons`": {$nl        `"zevqir`": {$nl          `"path`": `"./icons/zevqir.svg`"$nl        },$nl"
    $idx = $text.IndexOf($needle)
    $text = $text.Substring(0, $idx) + $repl + $text.Substring($idx + $needle.Length)
    $changed = $true
}

if ($text -notmatch '"zvk"\s*:') {
    $needle = "`"file_suffixes`": {$nl"
    if (-not $text.Contains($needle)) {
        throw "Could not find file_suffixes block in $jsonPath"
    }
    $repl = "`"file_suffixes`": {$nl        `"zvk`": `"zevqir`",$nl"
    $idx = $text.IndexOf($needle)
    $text = $text.Substring(0, $idx) + $repl + $text.Substring($idx + $needle.Length)
    $changed = $true
}

if ($changed) {
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($jsonPath, $text, $utf8NoBom)
}

# Validate JSON integrity (case-sensitive; PS5 ConvertFrom-Json rejects .pug-lintrc/.PUG-LINTRC)
if (Get-Command python -ErrorAction SilentlyContinue) {
    $null = python -c "import json,sys; json.load(open(sys.argv[1], encoding='utf-8'))" $jsonPath
    if ($LASTEXITCODE -ne 0) { throw "JSON validation failed for $jsonPath" }
}
Write-Output "[OK] Installed zevqir.svg -> $iconDst (json updated: $changed)"
Write-Output "[OK] Run 'zed: reload extensions' (Ctrl+Shift+P) in Zed."
