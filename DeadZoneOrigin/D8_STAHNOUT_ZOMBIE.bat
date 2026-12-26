@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if not errorlevel 1 (
  py -3 Tools\D8GetZombies.py
) else (
  where python >nul 2>nul
  if not errorlevel 1 (
    python Tools\D8GetZombies.py
  ) else (
    echo [D8] Neni nainstalovan Python 3.
  )
)
echo.
echo Dalsi krok v Unreal Editoru: Tools - Execute Python Script - D8ImportInUnreal.py
echo Pak spust D8CheckInUnreal.py a sleduj Output Log.
pause
endlocal
