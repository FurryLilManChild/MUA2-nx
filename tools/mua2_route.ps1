# mua2-nx (2026-12-08): the gameplay route as one input_script value (seconds from the first pad read; '@3r' holds the
# button for three of the game's pad reads). Title, Play Game, Begin Story, Yes (new game), then A every 6 s through
# the intro until -Until seconds. Gameplay starts at about 280 s of process time.
#   $s = & .\tools\mua2_route.ps1 -Until 330
# -Offset (2026-12-08): every press that many seconds later (a verify run reads the pad first about 8 s late).
param([int]$Until = 330, [double]$Offset = 0)
$s = "10:A@3r,14:START@3r,18:A@3r,22:START@3r,26:A@3r,30:DOWN@3r,31.5:DOWN@3r,33:A@3r,37:DOWN@3r,38.5:A@3r"
for ($t = 44; $t -le $Until; $t += 6) { $s += ",$($t):A@3r" }
if ($Offset -ne 0) {
    $s = (($s -split ',') | ForEach-Object { $p = $_ -split ':', 2; "$([double]$p[0] + $Offset):$($p[1])" }) -join ','
}
$s
