@echo off
call "%~dp0pc_env.bat" || exit /b 1
rem td-nx: local toolchain in usogeral (tools\td_env.bat)
cmake --build "%~dp0..\out\host" --target %1 -j %FILA_JOBS%
