@echo off
REM ============================================================================
REM  download.bat — Keil UV4 下载烧录脚本
REM  用法:  download.bat
REM  先执行增量编译，再调用 Flash Download 烧录到目标板
REM ============================================================================

set UV4_EXE=C:\APP\Keil_v5\UV4\UV4.exe
set PROJECT=..\Project\LowSensor.uvprojx
set TARGET=LowSoner
set LOG_FILE=download_log.txt

REM 检查 UV4 是否存在
if not exist "%UV4_EXE%" (
    echo [ERROR] UV4.exe not found: %UV4_EXE%
    exit /b 1
)

if not exist "%PROJECT%" (
    echo [ERROR] Project file not found: %PROJECT%
    exit /b 1
)

REM 先编译
echo [INFO] Building before download ...
"%UV4_EXE%" -b "%PROJECT%" -t "%TARGET%" -o "%LOG_FILE%" -j0
if %ERRORLEVEL% GTR 1 (
    echo [FAIL] Build failed, aborting download.
    if exist "%LOG_FILE%" type "%LOG_FILE%"
    exit /b %ERRORLEVEL%
)

REM 下载
echo [INFO] Downloading to target ...
"%UV4_EXE%" -f "%PROJECT%" -t "%TARGET%" -o "%LOG_FILE%" -j0

set DL_ERR=%ERRORLEVEL%

echo.
echo ============= Download Log =============
if exist "%LOG_FILE%" (
    type "%LOG_FILE%"
) else (
    echo [WARN] Log file not generated.
)
echo =========================================

if %DL_ERR% EQU 0 (
    echo [OK] Download succeeded.
) else (
    echo [FAIL] Download failed with error code: %DL_ERR%
)

exit /b %DL_ERR%
