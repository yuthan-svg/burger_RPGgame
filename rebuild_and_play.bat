@echo off
cd /d D:\cursova

if exist create_png_sprites.py (
    C:\Python315\python.exe create_png_sprites.py
    del /q create_png_sprites.py
)
if exist make_sandwich_stages.py (
    C:\Python315\python.exe make_sandwich_stages.py
    del /q make_sandwich_stages.py
)

echo === Fast rebuild of rpg_core.pyd (Release) ===
cmake --build build --config Release --target rpg_core
if %errorlevel% neq 0 (
    echo === BUILD FAILED ===
    pause
    exit /b 1
)
echo === DONE! Starting game... ===
C:\Python315\python.exe frontend\main.py
