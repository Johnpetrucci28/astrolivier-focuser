# Construit les 3 firmwares AstrOlivier Focuser a partir des sources de ce depot.
#   powershell -ExecutionPolicy Bypass -File construire.ps1            (AP, STA et BT)
#   powershell -ExecutionPolicy Bypass -File construire.ps1 BT         (une seule variante)
# Prerequis : arduino-cli (winget install ArduinoSA.CLI) et Python 3 (winget install Python.Python.3.12).
# La chaine de compilation ESP32 (core 3.3.8, ~2 Go) est installee dans firmware\.toolchain (ignore par git).
# Resultat : firmware\binaires\  (images completes a flasher a l'adresse 0x0)

# Option : -Data <dossier> pour reutiliser un dossier "data" arduino-cli ou le core esp32 3.3.8 est deja installe.
param([string[]]$Modes = @('AP', 'STA', 'BT'), [string]$Data = '')
$ErrorActionPreference = 'Stop'
$Modes = @($Modes | ForEach-Object { $_ -split '[,; ]+' } | Where-Object { $_ } | ForEach-Object { $_.ToUpper() })
foreach ($m in $Modes) { if ($m -notin 'AP', 'STA', 'BT') { throw "variante inconnue : $m (AP, STA ou BT)" } }
$F = $PSScriptRoot
$TC = Join-Path $F '.toolchain'
$BUILD = Join-Path $F '.build'
$OUT = Join-Path $F 'binaires'
$CORE = '3.3.8'
if (-not $Data) { $Data = Join-Path $TC 'data' }
$FQBN = 'esp32:esp32:esp32:PartitionScheme=no_ota'

$cli = (Get-Command arduino-cli -ErrorAction SilentlyContinue).Source
if (-not $cli -and (Test-Path 'C:\Program Files\Arduino CLI\arduino-cli.exe')) { $cli = 'C:\Program Files\Arduino CLI\arduino-cli.exe' }
if (-not $cli) { throw 'arduino-cli introuvable : winget install ArduinoSA.CLI' }
$py = (Get-Command python -ErrorAction SilentlyContinue).Source
if (-not $py) { throw 'Python introuvable : winget install Python.Python.3.12' }

# --- configuration locale d'arduino-cli (rien n'est ecrit dans le profil de l'utilisateur)
New-Item -ItemType Directory -Force $TC, $BUILD, $OUT | Out-Null
$cfg = Join-Path $TC 'arduino-cli.yaml'
@"
board_manager:
  additional_urls:
    - https://espressif.github.io/arduino-esp32/package_esp32_index.json
directories:
  data: $Data
  downloads: $TC\dl
  user: $TC\user
"@ | Set-Content -Encoding UTF8 $cfg
$A = @('--config-file', $cfg)

if (-not (Test-Path "$Data\packages\esp32\hardware\esp32\$CORE")) {
  Write-Host "Installation du core ESP32 $CORE (une seule fois, ~2 Go)..." -ForegroundColor Cyan
  & $cli @A core update-index
  & $cli @A core install "esp32:esp32@$CORE"
  if ($LASTEXITCODE) { throw 'installation du core ESP32 echouee' }
}
$tools = "$Data\packages\esp32\tools"
$esptool = Get-ChildItem "$tools\esptool_py\*\esptool.exe" | Select-Object -Last 1 -ExpandProperty FullName
$mklfs = Get-ChildItem "$tools\mklittlefs\*\mklittlefs.exe" | Select-Object -Last 1 -ExpandProperty FullName
$bootapp = "$Data\packages\esp32\hardware\esp32\$CORE\tools\partitions\boot_app0.bin"

$names = @{ AP = 'ACCESSPOINT'; STA = 'WIFI_MAISON'; BT = 'BLUETOOTH' }
foreach ($M in $Modes) {
  Write-Host "`n=== Variante $M ===" -ForegroundColor Cyan
  $d = Join-Path $BUILD $M
  if (Test-Path $d) { Remove-Item -Recurse -Force $d }
  New-Item -ItemType Directory -Force $d | Out-Null
  Copy-Item -Recurse (Join-Path $F 'myFP2E32Dev_323_02') $d
  $sk = Join-Path $d 'myFP2E32Dev_323_02'
  & $py -I (Join-Path $F 'astrolivier\patch_astrolivier.py') $sk $M
  if ($LASTEXITCODE) { throw "patch $M echoue" }
  $o = Join-Path $d 'out'
  & $cli @A compile -b $FQBN --libraries (Join-Path $F 'libraries') --output-dir $o $sk
  if ($LASTEXITCODE) { throw "compilation $M echouee" }
  # pages web (LittleFS, 1,9 Mo a 0x210000)
  & $mklfs -c (Join-Path $sk 'data') -p 256 -b 4096 -s 1966080 (Join-Path $o 'littlefs.bin')
  if ($LASTEXITCODE) { throw 'mklittlefs echoue' }
  # STA : pas d'image complete publiee (elle contiendrait un faux Wi-Fi) ; on alimente le kit wifi_maison
  $dst = if ($M -eq 'STA') { $d } else { $OUT }
  $img = Join-Path $dst "AstrOlivier_Focuser_$($names[$M])_COMPLET_0x0.bin"
  & $esptool --chip esp32 merge-bin -o $img 0x1000 "$o\myFP2E32Dev_323_02.ino.bootloader.bin" `
    0x8000 "$o\myFP2E32Dev_323_02.ino.partitions.bin" 0xe000 $bootapp `
    0x10000 "$o\myFP2E32Dev_323_02.ino.bin" 0x210000 "$o\littlefs.bin"
  if ($LASTEXITCODE) { throw 'assemblage echoue' }
  if ($M -eq 'STA') {   # kit "Wi-Fi de la maison" : pages web refaites avec VOTRE Wi-Fi au moment du flash
    $k = Join-Path $OUT 'wifi_maison\bins'
    Copy-Item "$o\myFP2E32Dev_323_02.ino.bin" "$k\firmware_station.bin" -Force
    Copy-Item "$o\myFP2E32Dev_323_02.ino.bootloader.bin" "$k\bootloader.bin" -Force
    Copy-Item "$o\myFP2E32Dev_323_02.ino.partitions.bin" "$k\partitions.bin" -Force
    Copy-Item $bootapp "$k\boot_app0.bin" -Force
  }
  Write-Host "OK : $img" -ForegroundColor Green
}
