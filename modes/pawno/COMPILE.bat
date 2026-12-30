@echo off
setlocal
pushd "%~dp0..\gamemodes"
"%~dp0pawncc.exe" "lonexs.pwn" "-i%~dp0include" "-i..\include" -S131072 -O1 -d0 -v2 "-o%~dp0..\gamemodes\lonexs.amx"
set "RC=%ERRORLEVEL%"
popd
echo Compiler exit code: %RC%
pause
exit /b %RC%
