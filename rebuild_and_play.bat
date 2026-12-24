@echo off
cd /d D:\cursova
echo === Fast rebuild of rpg_core.pyd (Release) ===
cmake --build build --config Release --target rpg_core
if %errorlevel% neq 0 (
    echo === BUILD FAILED ===
    pause
    exit /b 1
)
echo === DONE! Starting game... ===
C:\Python315\python.exe frontend\main.py
