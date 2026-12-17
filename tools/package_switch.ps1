# mua2-nx (2026-12-08): the Switch package, from katamari-nx's script (renut-ultimate base), as banjo-nx's builds/
# folders:
#   C:\MUA2-nx\out\builds\<date>_<time>_<name>\
#     COPY_TO_SD_switch_mua2-nx\       mua2-nx.nro, mua2.toml (dist's renut_play.toml, the player's settings: the only
#                                      toml the NRO reads, src/renut_app.h OnConfigurePaths), configs\ (renut.toml with
#                                      logs and diagnostics, renut_play.toml, renut_ab.toml), deko3d_shaders.bin (the
#                                      prebuilt DKSH cache, when there is one), game_root\ (your game files)
#     COPY_TO_SD_ROOT\atmosphere\contents\05D6EA1333487100\exefs\main.npdm   (the four-core forwarder NPDM; only with
#                                      -FourCore)
#     mua2-nx.elf                      the unstripped ELF of this NRO (crash offsets and profiles map to it)
#     source_<commit>.tgz              the source snapshot (git archive of the commit; no game data, no generated code)
#     README.txt, PACKAGE_NOTES.txt
# Nothing of the game's data goes in (the NRO holds the recompiled code; the DKSH cache is compiled shader code).
#   & .\tools\package_switch.ps1 -Name first [-Build app\out\switch] [-Notes <file>] [-Toml renut.toml]
# The disk is checked first (the request: if the disk is full, stop and say so).
param([string]$Name = "package", [string]$Build = "app\out\switch", [string]$Notes = "", [switch]$FourCore,
      [string]$Toml = "renut_play.toml")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$drive = (Split-Path -Qualifier $root).TrimEnd(':')
$free = (Get-PSDrive $drive).Free / 1GB
if ($free -lt 2) { throw ("{0}: has {1:N1} GB free: not packaging (stop and say so)" -f $drive, $free) }
$b = Join-Path $root $Build
$nro = Join-Path $b "renut.nro"
$elf = Join-Path $b "renut"
if (-not (Test-Path $nro)) { throw "no NRO at $nro" }
$stamp = Get-Date -Format "yyyy-MM-dd_HHmm"
$out = Join-Path (Split-Path -Parent $root) "out\builds\${stamp}_$Name"
$sd = Join-Path $out "COPY_TO_SD_switch_mua2-nx"
New-Item -ItemType Directory -Force $sd, (Join-Path $sd "configs"), (Join-Path $sd "game_root") | Out-Null
Copy-Item $nro (Join-Path $sd "mua2-nx.nro")
$dist = Join-Path $root "dist\switch\mua2-nx"
$builtin = Select-String -Path (Join-Path $b "CMakeCache.txt") -Pattern "^MUA2_BUILTIN_CONFIG:BOOL=ON" -Quiet
# A MUA2_BUILTIN_CONFIG build reads mua2.toml (the player's options over the compiled-in settings); a test build
# (MUA2_BUILTIN_CONFIG=OFF) reads the same name with a full toml.
Copy-Item (Join-Path $dist $Toml) (Join-Path $sd "mua2.toml")
Copy-Item (Join-Path $dist "renut.toml"), (Join-Path $dist "renut_play.toml"), (Join-Path $dist "renut_ab.toml") (Join-Path $sd "configs")
foreach ($f in @("out\deko3d_shaders\deko3d_shaders.bin", "out\renut_switch\deko3d_shaders.bin")) {
    $p = Join-Path $root $f
    if (Test-Path $p) { Copy-Item $p $sd -Force }
}
# The variants made ready before the game (s4ep2_prepare_shaders_list in the tomls). Not deko3d_variants.txt, the name
# banjo_deko3d_variant_log appends to.
$v = Join-Path $root "out\renut_switch\deko3d_variants.txt"
if (Test-Path $v) { Copy-Item $v (Join-Path $sd "deko3d_prepare.txt") -Force }
Set-Content -Path (Join-Path $sd "game_root\PUT_YOUR_GAME_FILES_HERE.txt") -Encoding ascii -Value `
    "Extract your own Marvel: Ultimate Alliance 2 disc here: default.xex, data\, movies\, packages\ and the rest (README.txt)."
if ($FourCore) {
    $npdm = Join-Path $out "COPY_TO_SD_ROOT\atmosphere\contents\05D6EA1333487100\exefs"
    New-Item -ItemType Directory -Force $npdm | Out-Null
    Copy-Item (Join-Path $root "tools\forwarder\mua2_main.npdm") (Join-Path $npdm "main.npdm")
}
if (Test-Path $elf) { Copy-Item $elf (Join-Path $out "mua2-nx.elf") }
Copy-Item (Join-Path $root "dist\switch\README.txt") $out
if (-not $Notes) { $Notes = Join-Path $root "dist\switch\PACKAGE_NOTES.txt" }
Copy-Item $Notes (Join-Path $out "PACKAGE_NOTES.txt")
Push-Location $root
try {
    $sha = (& git rev-parse --short=12 HEAD).Trim()
    & git archive --format=tar.gz -o (Join-Path $out "source_$sha.tgz") HEAD
} finally { Pop-Location }
$hash = (Get-FileHash -Algorithm SHA256 (Join-Path $sd "mua2-nx.nro")).Hash.ToLower()
Write-Output "package: $out (builtin config: $builtin)"
Write-Output ("NRO {0:N1} MB, sha256 {1}; commit {2}" -f ((Get-Item (Join-Path $sd "mua2-nx.nro")).Length / 1MB), $hash, $sha)
Get-ChildItem -Recurse $out | Where-Object { -not $_.PSIsContainer } | Select-Object FullName, Length | Format-Table -AutoSize
