@echo off
setlocal
cd /d "%~dp0"
set "DATA=%~dp0data"
if not exist "%DATA%\ChuyenBay.txt" (
    echo Khong tim thay "%DATA%\ChuyenBay.txt"
    pause
    exit /b 1
)
set "EXE=%~dp0PRO_CTDL_5.exe"
if not exist "%EXE%" set "EXE=%~dp0out\build\x64-Debug\PRO_CTDL_5.exe"
if not exist "%EXE%" set "EXE=%~dp0out\build\x64-Release\PRO_CTDL_5.exe"
if not exist "%EXE%" (
    echo Khong tim thay PRO_CTDL_5.exe. Hay chep EXE vao cung thu muc run.bat.
    pause
    exit /b 1
)
echo Du lieu: "%DATA%"
"%EXE%" "%DATA%"
pause
