@echo off
rem AstrOlivier Focuser - passerelle Alpaca USB pour N.I.N.A. (laisser la fenetre ouverte)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0passerelle_alpaca.ps1" %*
