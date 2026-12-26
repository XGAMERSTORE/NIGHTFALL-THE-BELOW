@echo off
setlocal
chcp 65001 >nul
cd /d "%~dp0"
title DEAD ZONE ORIGIN - PRIPRAVA VSECH MODELU

echo ============================================================
echo DEAD ZONE ORIGIN - JEDINÝ INSTALATOR MODELŮ A TEXTUR

echo ============================================================
echo.
echo Pripravi D7 postavy, D8 zombie a D13 Sabrinu.
echo Pokud ma D7 kompresi Meshopt, potrebuje take Node.js LTS.
echo Blender a Python 3 musi byt nainstalovane.
echo Po dokonceni spustis jeden PY soubor uvnitr Unreal Editoru.
echo.
where py >nul 2>nul
if not errorlevel 1 (
    py -3 "Tools\DEAD_ZONE_INSTALOVAT_VSE.py" --prepare
    if errorlevel 1 (set "RESULT=2") else (set "RESULT=0")
    goto finished
)
where python >nul 2>nul
if not errorlevel 1 (
    python "Tools\DEAD_ZONE_INSTALOVAT_VSE.py" --prepare
    if errorlevel 1 (set "RESULT=2") else (set "RESULT=0")
    goto finished
)
echo [CHYBA] Python 3 neni v PATH. Nainstaluj Python 3 z python.org.
set "RESULT=1"
:finished
echo.
echo ============================================================
echo VYSLEDEK: %RESULT%
echo Podrobny log: Saved\DEAD_ZONE_INSTALACE_VSE_LOG.txt
echo Report:       Saved\DEAD_ZONE_INSTALACE_VSE_VYSLEDEK.json
echo.
echo DALSI KROK V UNREAL ENGINE:
echo Tools ^> Execute Python Script
echo Vyber: HorrorGame\Tools\DEAD_ZONE_INSTALOVAT_VSE.py
echo.
echo Jestli je RESULT nenulovy, nektere assety chybi - viz log.
echo ============================================================
pause
exit /b %RESULT%
