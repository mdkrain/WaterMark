@echo off
chcp 65001 >nul
echo ========================================
echo   图片水印工具 - Windows 注册脚本
echo ========================================
echo.

REM 获取当前脚本所在目录
set "SCRIPT_DIR=%~dp0"
set "EXE_PATH=%SCRIPT_DIR%build\watermark.exe"

REM 检查 watermark.exe 是否存在
if not exist "%EXE_PATH%" (
    echo [错误] 未找到 watermark.exe
    echo 请先编译项目，确保 build\watermark.exe 存在
    pause
    exit /b 1
)

echo [信息] 程序路径: %EXE_PATH%
echo.
echo 需要管理员权限运行此脚本...

REM 检查管理员权限
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [错误] 请以管理员身份运行此脚本
    echo 右键点击此文件 -^> 以管理员身份运行
    pause
    exit /b 1
)

REM ==========================================
REM 1. 注册右键菜单 "添加水印"
REM ==========================================
echo [注册] 右键菜单项...

REM JPEG
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.jpg\shell\AddWatermark" /ve /d "添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.jpg\shell\AddWatermark" /v "Icon" /d "\"%EXE_PATH%\",0" /f >nul
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.jpg\shell\AddWatermark\command" /ve /d "\"%EXE_PATH%\" \"%%1\"" /f >nul

REM PNG
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.png\shell\AddWatermark" /ve /d "添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.png\shell\AddWatermark" /v "Icon" /d "\"%EXE_PATH%\",0" /f >nul
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.png\shell\AddWatermark\command" /ve /d "\"%EXE_PATH%\" \"%%1\"" /f >nul

REM 其他格式 (WebP, BMP, TIFF)
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.webp\shell\AddWatermark" /ve /d "添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.webp\shell\AddWatermark\command" /ve /d "\"%EXE_PATH%\" \"%%1\"" /f >nul

reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.bmp\shell\AddWatermark" /ve /d "添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\SystemFileAssociations\.bmp\shell\AddWatermark\command" /ve /d "\"%EXE_PATH%\" \"%%1\"" /f >nul

REM ==========================================
REM 2. 注册文件夹右键菜单 (批量处理)
REM ==========================================
echo [注册] 文件夹批量处理菜单...
reg add "HKEY_CLASSES_ROOT\Directory\shell\AddWatermarkBatch" /ve /d "批量添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\Directory\shell\AddWatermarkBatch" /v "Icon" /d "\"%EXE_PATH%\",0" /f >nul
reg add "HKEY_CLASSES_ROOT\Directory\shell\AddWatermarkBatch\command" /ve /d "\"%EXE_PATH%\" \"%%1\"" /f >nul

reg add "HKEY_CLASSES_ROOT\Directory\Background\shell\AddWatermarkBatch" /ve /d "批量添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\Directory\Background\shell\AddWatermarkBatch\command" /ve /d "\"%EXE_PATH%\" \"%%V\"" /f >nul

REM ==========================================
REM 3. 注册 "打开方式" 列表
REM ==========================================
echo [注册] 打开方式列表...

REM 注册应用程序
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe" /v "FriendlyAppName" /d "添加水印" /f >nul
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe\shell\open\command" /ve /d "\"%EXE_PATH%\" \"%%1\"" /f >nul
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe\SupportedTypes" /v ".jpg" /d "" /f >nul
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe\SupportedTypes" /v ".jpeg" /d "" /f >nul
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe\SupportedTypes" /v ".png" /d "" /f >nul
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe\SupportedTypes" /v ".webp" /d "" /f >nul
reg add "HKEY_CLASSES_ROOT\Applications\watermark.exe\SupportedTypes" /v ".bmp" /d "" /f >nul

REM 将程序添加到各扩展名的 OpenWithList
reg add "HKEY_CLASSES_ROOT\.jpg\OpenWithList\watermark.exe" /f >nul
reg add "HKEY_CLASSES_ROOT\.jpeg\OpenWithList\watermark.exe" /f >nul
reg add "HKEY_CLASSES_ROOT\.png\OpenWithList\watermark.exe" /f >nul
reg add "HKEY_CLASSES_ROOT\.webp\OpenWithList\watermark.exe" /f >nul
reg add "HKEY_CLASSES_ROOT\.bmp\OpenWithList\watermark.exe" /f >nul

echo.
echo ========================================
echo   注册完成!
echo ========================================
echo.
echo 功能清单:
echo   1. 右键菜单 "添加水印"
echo   2. 文件夹右键 "批量添加水印"
echo   3. "打开方式" 中包含 watermark.exe
echo.
pause
