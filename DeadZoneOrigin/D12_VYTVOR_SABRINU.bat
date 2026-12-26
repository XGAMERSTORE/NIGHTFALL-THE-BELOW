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
    echo Blender nebyl nalezen. Nainstaluj Blender a spust skript znovu.
    pause
    exit /b 1
)
"%BLENDER_EXE%" --background --python "Tools\D12_CreateSabrinaPBRAndAnimations_Blender.py"
if errorlevel 1 (
    echo Pri exportu vznikla chyba. Posli vystup konzole.
    pause
    exit /b 1
)
echo FBX vytvoreny. Unreal: Tools - Execute Python Script:
echo Tools/D12ImportSabrinaMaterialsAndCastInUnreal.py
echo Tools/D12CheckSabrinaInUnreal.py
pause
