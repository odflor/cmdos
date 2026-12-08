@echo off
call "%~dp0..\common\build-c128.cmd" "%~dp0main.c" "%~dp0crazylander.prg"
exit /b %errorlevel%
