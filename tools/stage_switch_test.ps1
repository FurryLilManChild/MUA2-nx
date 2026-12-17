# mua2-nx (2026-12-08, the user: "put those in a consistent folder (somewhere in MUA2-nx\mua2-nx\out\sd\)"): the
# newest package's SD files, staged in ONE folder that mirrors the console's sdmc:/switch/mua2-nx/:
#
#   out\sd\switch\mua2-nx\   mua2-nx.nro, mua2.toml, deko3d_shaders.bin, deko3d_prepare.txt, configs\,
#                            dlc\ (the DLC packages from C:\MUA2-nx\assets, when there are any), BUILD.txt
#
# Copy the folder's contents over sdmc:/switch/mua2-nx/ (game_root\ is not in it: the game files stay where they are).
# Files of this folder only are replaced; nothing on the SD card is deleted. out\ is git-ignored: the DLC (game data) is
# never committed.
#
#   .\tools\stage_switch_test.ps1                   the newest folder in out\builds
#   .\tools\stage_switch_test.ps1 -Package <dir>    a given package folder
param([string]$Package = "", [string]$Changes = "")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$builds = Join-Path (Split-Path -Parent $root) "out\builds"
if (-not $Package) {
    $Package = (Get-ChildItem $builds -Directory | Sort-Object Name | Select-Object -Last 1).FullName
}
$src = Join-Path $Package "COPY_TO_SD_switch_mua2-nx"
if (-not (Test-Path (Join-Path $src "mua2-nx.nro"))) { throw "no package SD folder at $src" }
$stage = Join-Path $root "out\sd\switch\mua2-nx"
New-Item -ItemType Directory -Force $stage, (Join-Path $stage "configs") | Out-Null
foreach ($f in @("mua2-nx.nro", "mua2.toml", "deko3d_shaders.bin", "deko3d_prepare.txt")) {
    $p = Join-Path $src $f
    if (Test-Path $p) { Copy-Item $p $stage -Force }
}
Copy-Item (Join-Path $src "configs\*") (Join-Path $stage "configs") -Force
# The DLC packages: every Xbox 360 package file (LIVE / PIRS / CON magic) under assets, flat in dlc\ (the port reads
# subfolders too; flat is simpler to copy).
$assets = Join-Path (Split-Path -Parent $root) "assets"
$dlc = @()
if (Test-Path $assets) {
    foreach ($f in Get-ChildItem $assets -Recurse -File | Where-Object { $_.Extension -eq "" -and $_.Length -gt 4096 }) {
        $fs = [System.IO.File]::OpenRead($f.FullName)
        $magic = New-Object byte[] 4
        [void]$fs.Read($magic, 0, 4)
        $fs.Close()
        $m = [System.Text.Encoding]::ASCII.GetString($magic)
        if ($m -eq "LIVE" -or $m -eq "PIRS" -or $m -eq "CON ") { $dlc += $f }
    }
}
if ($dlc.Count) {
    $d = Join-Path $stage "dlc"
    New-Item -ItemType Directory -Force $d | Out-Null
    foreach ($f in $dlc) {
        $t = Join-Path $d $f.Name
        if (-not (Test-Path $t) -or (Get-Item $t).Length -ne $f.Length) { Copy-Item $f.FullName $t -Force }
    }
}
$hash = (Get-FileHash -Algorithm SHA256 (Join-Path $stage "mua2-nx.nro")).Hash.ToLower()
$lines = @(
    "mua2-nx test build, staged $(Get-Date -Format 'yyyy-MM-dd HH:mm')",
    "package: $(Split-Path -Leaf $Package)",
    "mua2-nx.nro SHA-256: $hash",
    "DLC packages in dlc\: $($dlc.Count)",
    "",
    "Copy everything in this folder over sdmc:/switch/mua2-nx/ (replace files when asked)."
)
if ($Changes) { $lines += @("", "What changed:", $Changes) }
Set-Content -Path (Join-Path $stage "BUILD.txt") -Encoding ascii -Value $lines
Write-Output ("staged {0} in {1}; NRO sha256 {2}; {3} DLC package(s)" -f (Split-Path -Leaf $Package), $stage, $hash, $dlc.Count)
