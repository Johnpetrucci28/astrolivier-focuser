@echo off
rem Installe la passerelle du focuser en arriere-plan (demarrage automatique, aucune fenetre)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0installer.ps1" %*
pause
