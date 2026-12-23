# Installe la passerelle du focuser en arriere-plan pour l'utilisateur courant (sans droits administrateur).
#   installer.bat                 installe, demarre, et relance a chaque ouverture de session Windows
#   installer.bat -Port COM13     idem, en indiquant le port habituel du focuser
#   installer.bat -Desinstaller   arrete et retire tout
param([string]$Port = '', [switch]$Desinstaller)
$ErrorActionPreference = 'Stop'
$base = Join-Path $env:LOCALAPPDATA 'AstrOlivier'
$d = Join-Path $base 'passerelle_alpaca'
$lien = Join-Path ([Environment]::GetFolderPath('Startup')) 'AstrOlivier Focuser.lnk'

# arreter la passerelle en cours (seulement elle)
Get-CimInstance Win32_Process -Filter "Name='powershell.exe'" |
  Where-Object { $_.ProcessId -ne $PID -and $_.CommandLine -like '*passerelle_alpaca.ps1*' } |
  ForEach-Object { Stop-Process -Id $_.ProcessId -Force }

if ($Desinstaller) {
  Remove-Item $lien -ErrorAction SilentlyContinue
  Write-Host 'Passerelle arretee, demarrage automatique retire.' -ForegroundColor Green
  exit
}

New-Item -ItemType Directory -Force $d | Out-Null
if ($PSScriptRoot -ne $d) { foreach ($f in 'passerelle_alpaca.ps1', 'passerelle_alpaca.bat', 'installer.ps1', 'installer.bat', 'README.md') { Copy-Item (Join-Path $PSScriptRoot $f) $d -Force } }
if ($Port) { [IO.File]::WriteAllText((Join-Path $base 'port.txt'), $Port.ToUpper()) }

# lanceur sans fenetre
$vbs = Join-Path $d 'lancer_invisible.vbs'
@'
d = CreateObject("Scripting.FileSystemObject").GetParentFolderName(WScript.ScriptFullName)
CreateObject("WScript.Shell").Run "powershell.exe -NoProfile -ExecutionPolicy Bypass -File """ & d & "\passerelle_alpaca.ps1"" -Service", 0, False
'@ | Set-Content $vbs -Encoding Ascii
$l = (New-Object -ComObject WScript.Shell).CreateShortcut($lien)
$l.TargetPath = "$env:SystemRoot\System32\wscript.exe"
$l.Arguments = "`"$vbs`""
$l.WorkingDirectory = $d
$l.Save()
Start-Process $l.TargetPath $l.Arguments

$ok = $false
for ($i = 0; $i -lt 20 -and -not $ok; $i++) { Start-Sleep 1; try { $ok = [bool](Invoke-RestMethod 'http://127.0.0.1:32323/management/apiversions' -TimeoutSec 2) } catch { } }
if ($ok) { Write-Host 'Passerelle installee : elle tourne en arriere-plan. Dans N.I.N.A., cliquer sur Connecter suffit.' -ForegroundColor Green }
else { Write-Host "La passerelle ne repond pas : voir $base\passerelle_alpaca.log" -ForegroundColor Red; exit 1 }
