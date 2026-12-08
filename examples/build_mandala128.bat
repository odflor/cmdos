@echo off
call "%~dp0common\build-c128.cmd" "%~dp0mandala128.c" "%~dp0mandala128.prg"
exit /b %errorlevel%
