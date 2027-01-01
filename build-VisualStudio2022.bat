@echo off
rem Generates build\reylib.sln
setlocal
cd /d "%~dp0"
set PREMAKE=premake5
if exist premake5.exe set PREMAKE=.\premake5.exe

%PREMAKE% vs2022 %* || goto failed
echo.
echo Open build\reylib.sln
exit /b 0

:failed
echo.
echo Could not generate the projects. This needs premake5 in this folder or in the PATH, see README.md
pause
exit /b 1
