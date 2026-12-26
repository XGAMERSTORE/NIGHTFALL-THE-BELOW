@echo off
setlocal
cd /d "%~dp0"
if not exist "%~dp0HorrorGame.uproject" (
 echo CHYBA: Spust soubor ve slozce, kde je HorrorGame.uproject.
 pause
 exit /b 1
)
where powershell.exe >nul 2>nul
if errorlevel 1 (
 echo CHYBA: Windows PowerShell neni dostupny.
 pause
 exit /b 1
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\DiagnoseBuild.ps1"
echo.
echo Presny vypis hledej v souboru BUILD_ERRORS.txt nebo BUILD_FULL_LOG.txt.
pause
endlocal
