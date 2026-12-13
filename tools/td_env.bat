@echo off
rem td-nx: portable toolchain folder. Called by pc_env.bat and build_switch.bat.
rem Set TD_TOOLCHAIN to that folder first, e.g.  set "TD_TOOLCHAIN=X:\toolchain"
rem (layout: compilacao\msvc-portable, compilacao\cmake, compilacao\ninja, compilacao\msys2-portable, python-3.13.16,
rem  devkitpro, mesa-horizon-26.2.4).
if not defined TD_TOOLCHAIN (echo TD_TOOLCHAIN is not set: see tools\td_env.bat & exit /b 1)
set "U=%TD_TOOLCHAIN%"
set "U_FWD=%TD_TOOLCHAIN:\=/%"
rem MSVC 14.52 + Windows SDK 10.0.28000 (portable)
call "%U%\compilacao\msvc-portable\msvc\setup_x64.bat" >nul || exit /b 1
rem Python, CMake, Ninja in front of PATH
set "PYTHON_EXE=%U_FWD%/python-3.13.16/python.exe"
set "PATH=%U%\python-3.13.16;%U%\compilacao\cmake\cmake-4.4.4-windows-x86_64\bin;%U%\compilacao\ninja;%PATH%"
rem clang (MSYS2 clang64) driving the MSVC ABI
set "LLVM_BIN=%U_FWD%/compilacao/msys2-portable/msys2/msys64/clang64/bin"
rem devkitPro and Mesa NVK SDK for the Switch build
set "DEVKITPRO=%U_FWD%/devkitpro"
set "NVK_SDK=%U_FWD%/mesa-horizon-26.2.4/opt/devkitpro/portlibs/switch"
rem TEMP without spaces, inside the toolchain folder
set "TEMP=%U%\work\tmp"
set "TMP=%U%\work\tmp"
set REX_CMAKE_COMPILERS=-DCMAKE_C_COMPILER=%LLVM_BIN%/clang.exe -DCMAKE_CXX_COMPILER=%LLVM_BIN%/clang++.exe -DCMAKE_C_COMPILER_TARGET=x86_64-pc-windows-msvc -DCMAKE_CXX_COMPILER_TARGET=x86_64-pc-windows-msvc -DCMAKE_LINKER_TYPE=LLD -DCMAKE_RC_COMPILER=%LLVM_BIN%/llvm-rc.exe -DCMAKE_AR=%LLVM_BIN%/llvm-ar.exe "-DCMAKE_C_FLAGS=-march=x86-64-v2" "-DCMAKE_CXX_FLAGS=-march=x86-64-v2" -DPYTHON_EXECUTABLE=%PYTHON_EXE% -DPython3_EXECUTABLE=%PYTHON_EXE%
exit /b 0
