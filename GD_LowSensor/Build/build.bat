@echo off
REM ============================================================================
REM  build.bat — Keil UV4 批量编译脚本
REM  用法:  build.bat [rebuild]
REM         build.bat          — 增量编译
REM         build.bat rebuild  — 全量重新编译
REM ============================================================================

set UV4_EXE=C:\APP\Keil_v5\UV4\UV4.exe
set PROJECT=..\Project\LowSensor.uvprojx
set TARGET=LowSoner
set LOG_FILE=build_log.txt

REM 检查 UV4 是否存在
if not exist "%UV4_EXE%" (
    echo [ERROR] UV4.exe not found: %UV4_EXE%
    exit /b 1
)

REM 检查工程文件是否存在
if not exist "%PROJECT%" (
    echo [ERROR] Project file not found: %PROJECT%
    exit /b 1
)

REM 判断编译模式
if /i "%1"=="rebuild" (
    echo [INFO] Rebuilding target: %TARGET% ...
    "%UV4_EXE%" -r "%PROJECT%" -t "%TARGET%" -o "%LOG_FILE%" -j0
) else (
    echo [INFO] Building target: %TARGET% ...
    "%UV4_EXE%" -b "%PROJECT%" -t "%TARGET%" -o "%LOG_FILE%" -j0
)

set BUILD_ERR=%ERRORLEVEL%

REM 输出编译日志
echo.
echo ================ Build Log ================
if exist "%LOG_FILE%" (
    type "%LOG_FILE%"
) else (
    echo [WARN] Log file not generated.
)
echo ============================================

REM 判断结果
if %BUILD_ERR% EQU 0 (
    echo [OK] Build succeeded.
) else if %BUILD_ERR% EQU 1 (
    echo [WARN] Build completed with warnings.
) else (
    echo [FAIL] Build failed with error code: %BUILD_ERR%
)

exit /b %BUILD_ERR%
