@echo off
setlocal
cd /d "%~dp0"
set "BLENDER_EXE="
for %%X in (blender.exe) do if not "%%~$PATH:X"=="" set "BLENDER_EXE=%%~$PATH:X"
if not defined BLENDER_EXE (
    for %%V in (5.0 4.5 4.4 4.3 4.2 4.1 4.0) do (
        if exist "C:\Program Files\Blender Foundation\Blender %%V\blender.exe" set "BLENDER_EXE=C:\Program Files\Blender Foundation\Blender %%V\blender.exe"
    )
)
if not defined BLENDER_EXE (
    echo Blender nebyl nalezen. Pridej ho do PATH nebo nainstaluj Blender.
    pause
    exit /b 1
)
"%BLENDER_EXE%" --background --python "Tools\D13_CreateSabrinaSecondaryMotion_Blender.py"
if errorlevel 1 (
    echo Chyba exportu. Posli vypis Blender konzole.
    pause
    exit /b 1
)
echo D13 FBX hotove. Unreal Editor: Tools - Execute Python Script:
echo Tools/D13ImportSabrinaInUnreal.py
echo Tools/D13CheckSabrinaInUnreal.py
pause
