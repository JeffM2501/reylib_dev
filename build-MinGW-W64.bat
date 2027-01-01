@echo off
rem Generates the makefiles and builds everything into bin\x64\Debug
setlocal
cd /d "%~dp0"
set PREMAKE=premake5
if exist premake5.exe set PREMAKE=.\premake5.exe

%PREMAKE% gmake2 %* || goto failed
make -C build SHELL=CMD config=debug_x64 || goto failed
exit /b 0

:failed
echo.
echo The build failed. This needs MinGW-W64 in the PATH, and premake5 in this folder or in the PATH, see README.md
pause
exit /b 1
