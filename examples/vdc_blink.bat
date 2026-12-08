@echo off
call "%~dp0common\build-c128.cmd" "%~dp0vdc_blink.c" "%~dp0vdc_blink.prg"
exit /b %errorlevel%
