@echo off
call "%~dp0common\build-c128.cmd" "%~dp0vdc_random_art.c" "%~dp0vdc_random_art.prg"
exit /b %errorlevel%
