@echo off
setlocal

rem Arrancar CMD-OS con el lanzador normal.
call "%~dp0run-vice.cmd" %*
exit /b %errorlevel%
