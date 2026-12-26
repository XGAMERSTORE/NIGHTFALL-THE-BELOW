@echo off
setlocal
cd /d "%~dp0"
set "BLENDER_EXE="
for %%X in (blender.exe) do if not "%%~$PATH:X"=="" set "BLENDER_EXE=%%~$PATH:X"
if not defined BLENDER_EXE (
    for %%V in (5.0 4.5 4.4 4.3 4.2 4.1 4.0 3.6) do (
        if exist "C:\Program Files\Blender Foundation\Blender %%V\blender.exe" set "BLENDER_EXE=C:\Program Files\Blender Foundation\Blender %%V\blender.exe"
    )
)
if not defined BLENDER_EXE (
    echo NENALEZEN BLENDER: Nainstaluj Blender a spust tento BAT znovu.
    echo https://www.blender.org/download/
    pause
    exit /b 1
)
echo Pouzivam: "%BLENDER_EXE%"
"%BLENDER_EXE%" --background --python "Tools\D11_CreateRiggedSabrinaFBX_Blender.py"
if errorlevel 1 (
    echo CHYBA: Precti vystup Blenderu vyse.
    pause
    exit /b 1
)
echo.
echo HOTOVO. Otevri Unreal Editor a spust:
echo Tools/D10ImportSabrinaInUnreal.py
echo Potom: Tools/D10CheckSabrinaInUnreal.py
pause
