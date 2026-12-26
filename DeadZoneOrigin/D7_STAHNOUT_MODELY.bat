@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if not errorlevel 1 (
    py -3 Tools\D7PrepareCC0Characters.py
) else (
    where python >nul 2>nul
    if not errorlevel 1 (
        python Tools\D7PrepareCC0Characters.py
    ) else (
        echo [D7] Python 3 nebyl nalezen. Nainstaluj Python 3, pak spust znovu.
    )
)
echo.
echo Dalsi krok: V Unreal Editoru Tools ^> Execute Python Script
set /p D7_TMP="Stiskni Enter pro ukonceni... "
endlocal
