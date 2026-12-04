# Cree la cle de signature Android de l'appli AstrOlivier Focuser (a lancer UNE seule fois).
# - keytool te demande toi-meme le mot de passe : il n'est ecrit nulle part.
# - Le fichier .jks est cree HORS du depot git (dans Documents\AstrOlivier-Signature).
# - Le contenu a coller dans le secret GitHub FOCUSER_KEYSTORE_B64 est copie dans le presse-papiers.
# GARDE le .jks et son mot de passe precieusement (sauvegarde) : sans eux, impossible de publier
# une mise a jour installable par-dessus l'appli deja installee.

$ErrorActionPreference = 'Stop'
$keytool = (Get-Command keytool -ErrorAction SilentlyContinue).Source
if (-not $keytool) { $keytool = Get-ChildItem 'C:\Program Files\Microsoft\jdk-*\bin\keytool.exe' | Select-Object -First 1 -ExpandProperty FullName }
if (-not $keytool) { throw "keytool introuvable (installer un JDK)" }

$dir = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'AstrOlivier-Signature'
New-Item -ItemType Directory -Force $dir | Out-Null
$jks = Join-Path $dir 'astrolivier-focuser.jks'
if (Test-Path $jks) { throw "La cle existe deja : $jks (ne pas la recreer, sinon les mises a jour ne s'installeront plus)" }

Write-Host "Creation de la cle. Choisis un mot de passe solide (6 caracteres minimum) et note-le." -ForegroundColor Cyan
& $keytool -genkeypair -v -keystore $jks -storetype PKCS12 -alias astrolivier -keyalg RSA -keysize 4096 -validity 10000 `
  -dname "CN=AstrOlivier, OU=Focuser, O=AstrOlivier, C=FR"
if ($LASTEXITCODE -ne 0) { throw "keytool a echoue" }

[Convert]::ToBase64String([IO.File]::ReadAllBytes($jks)) | Set-Clipboard
Write-Host ""
Write-Host "Cle creee : $jks" -ForegroundColor Green
& $keytool -list -v -keystore $jks -alias astrolivier | Select-String 'SHA256:'
Write-Host ""
Write-Host "Le contenu du secret FOCUSER_KEYSTORE_B64 est dans le presse-papiers." -ForegroundColor Yellow
Write-Host "Sur GitHub : depot astrolivier-focuser > Settings > Secrets and variables > Actions > New repository secret"
Write-Host "  FOCUSER_KEYSTORE_B64      = (coller le presse-papiers)"
Write-Host "  FOCUSER_KEYSTORE_PASSWORD = ton mot de passe"
Write-Host "  FOCUSER_KEY_ALIAS         = astrolivier"
