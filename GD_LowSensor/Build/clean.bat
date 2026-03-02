@echo off
REM ============================================================================
REM  clean.bat — 清理编译中间文件
REM ============================================================================

echo [INFO] Cleaning build artifacts ...

set OBJ_DIR=..\Project\Objects
set LST_DIR=..\Project\Listings

if exist "%OBJ_DIR%" (
    del /q "%OBJ_DIR%\*.o"   2>nul
    del /q "%OBJ_DIR%\*.d"   2>nul
    del /q "%OBJ_DIR%\*.axf" 2>nul
    del /q "%OBJ_DIR%\*.hex" 2>nul
    del /q "%OBJ_DIR%\*.bin" 2>nul
    del /q "%OBJ_DIR%\*.htm" 2>nul
    del /q "%OBJ_DIR%\*.map" 2>nul
    del /q "%OBJ_DIR%\*.lnp" 2>nul
    del /q "%OBJ_DIR%\*.sct" 2>nul
    del /q "%OBJ_DIR%\*.dep" 2>nul
    del /q "%OBJ_DIR%\*.crf" 2>nul
    echo   Cleaned: %OBJ_DIR%
)

if exist "%LST_DIR%" (
    del /q "%LST_DIR%\*.lst" 2>nul
    del /q "%LST_DIR%\*.map" 2>nul
    echo   Cleaned: %LST_DIR%
)

REM 清理本地日志
del /q build_log.txt    2>nul
del /q download_log.txt 2>nul

echo [OK] Clean done.
