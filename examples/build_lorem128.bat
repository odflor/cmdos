@echo off
call "%~dp0common\build-c128.cmd" "%~dp0lorem128.c" "%~dp0lorem128.prg"
exit /b %errorlevel%
