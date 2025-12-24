@echo off
chcp 65001 >nul
echo ========================================
echo   图片水印工具 - 取消注册
echo ========================================
echo.

REM 检查管理员权限
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo [错误] 请以管理员身份运行此脚本
    pause
    exit /b 1
)

echo [移除] 右键菜单...
reg delete "HKEY_CLASSES_ROOT\SystemFileAssociations\.jpg\shell\AddWatermark" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\SystemFileAssociations\.png\shell\AddWatermark" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\SystemFileAssociations\.webp\shell\AddWatermark" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\SystemFileAssociations\.bmp\shell\AddWatermark" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\Directory\shell\AddWatermarkBatch" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\Directory\Background\shell\AddWatermarkBatch" /f >nul 2>&1

echo [移除] 打开方式注册...
reg delete "HKEY_CLASSES_ROOT\Applications\watermark.exe" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\.jpg\OpenWithList\watermark.exe" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\.jpeg\OpenWithList\watermark.exe" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\.png\OpenWithList\watermark.exe" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\.webp\OpenWithList\watermark.exe" /f >nul 2>&1
reg delete "HKEY_CLASSES_ROOT\.bmp\OpenWithList\watermark.exe" /f >nul 2>&1

echo.
echo [完成] 所有注册项已清理
pause
