@echo off
setlocal
rem Execute em "x86 Native Tools Command Prompt for VS 2022".
cd /d "%~dp0.."
where cl.exe >NUL 2>&1
if errorlevel 1 (
  echo ERRO: cl.exe nao encontrado. Abra o x86 Native Tools Command Prompt for VS 2022.
  exit /b 1
)
cmake -S . -B build\windows-x86 -G "Visual Studio 17 2022" -A Win32 -DMACSLANG_DEFAULT_TARGET=windows-x86 -DMACSLANG_DEFAULT_TOOLCHAIN=msvc
if errorlevel 1 exit /b 1
cmake --build build\windows-x86 --config Debug
if errorlevel 1 exit /b 1
ctest --test-dir build\windows-x86 -C Debug --output-on-failure
if errorlevel 1 exit /b 1
echo Compilador disponivel em build\windows-x86\Debug\macsc.exe
endlocal
