@echo off
setlocal
pushd "%~dp0.."
set "build=%TEMP%\week7_ring_%RANDOM%_%RANDOM%"
mkdir "%build%" || exit /b 1
cl /nologo /W4 /I"firmware\User" "tests\test_ring_buffer.c" "firmware\User\ring_buffer.c" /Fo"%build%\\" /Fe"%build%\ring.exe"
if errorlevel 1 goto failed
"%build%\ring.exe"
if errorlevel 1 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
