@echo off
setlocal
set "compiler=cl65.exe"
where cl65.exe >nul 2>&1
if errorlevel 1 (
    set "compiler=C:\cc65\bin\cl65.exe"
    if exist "D:\temp\cc65\bin\cl65.exe" set "compiler=D:\temp\cc65\bin\cl65.exe"
)
"%compiler%" -t c128 -O -o "%~2" "%~1"
exit /b %errorlevel%
