@echo off
setlocal

:: Usage: Build.bat [release] [analyze] [profile] [test] [install]

set MODE=debug
set ANALYZE=0
set TEST=0
set PROFILE=0
set INSTALL=0
for %%A in (%*) do (
    if /i "%%A"=="release" set MODE=release
    if /i "%%A"=="analyze" set ANALYZE=1
    if /i "%%A"=="test" set TEST=1
    if /i "%%A"=="profile" set PROFILE=1
    if /i "%%A"=="install" set INSTALL=1
)

:: Load the MSVC/Windows SDK environment once per shell.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if defined VCINSTALLDIR goto :env_ready
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSROOT=%%I"
:: vcvars itself looks for vswhere on PATH.
set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
:env_ready

set CLANG=clang
where clang >nul 2>nul || set "CLANG=%VCINSTALLDIR%Tools\Llvm\x64\bin\clang.exe"
set RC=llvm-rc
where llvm-rc >nul 2>nul || set "RC=%VCINSTALLDIR%Tools\Llvm\x64\bin\llvm-rc.exe"

set ROOT=%~dp0
set OUT=%ROOT%Bin\%MODE%
if not exist "%OUT%" mkdir "%OUT%"

set CFLAGS=-std=c23 -Wall -Wextra -Wpedantic -Wconversion -Wno-unused-parameter -Wno-unused-function -I"%ROOT%Source" -D_CRT_SECURE_NO_WARNINGS -g
:: The release build has no console window; debug keeps one for logs.
set APP_LINK=-luser32 -lgdi32 -lopengl32 -ldwrite -lshell32 -lole32 -ladvapi32 -lshlwapi -lruntimeobject -lshcore -ldwmapi -lversion -lwinmm -lnetapi32 -lmpr -lrstrtmgr
:: The DirectWrite adapter is the only C++ and uses no C++ runtime features.
set CXXFLAGS=-std=c++20 -Wall -Wextra -fno-exceptions -fno-rtti -I"%ROOT%Source" -g
:: Release links pass the linker's removal of unused and identical code, which debug info turns off by default and which takes a quarter off the executable.
if "%MODE%"=="release" (
    set CFLAGS=%CFLAGS% -O2 -DNDEBUG
    set CXXFLAGS=%CXXFLAGS% -O2 -DNDEBUG
    set APP_LINK=%APP_LINK% -Wl,/SUBSYSTEM:WINDOWS -Wl,/ENTRY:mainCRTStartup -Wl,/OPT:REF,/OPT:SAFEICF
) else (
    set CFLAGS=%CFLAGS% -O0 -DDEBUG
    set CXXFLAGS=%CXXFLAGS% -O0 -DDEBUG
)
if "%PROFILE%"=="1" set CFLAGS=%CFLAGS% -DPROFILE
:: EXTRA_CFLAGS passes ad-hoc defines such as -DLOG_EVENTS.
set CFLAGS=%CFLAGS% %EXTRA_CFLAGS%
:: LANTERN_VERSION, such as 1.2.3 for a release, is the version the app and its executable's details show. Without it, git describes the build: the last v tag and the commits since it, or 0.1.0 and the commit while there is no tag, and 0.1.0 alone outside a repository.
:: A substring of an undefined variable breaks the line it is on, so those lines are reached only once git has named the build.
if defined LANTERN_VERSION goto :version_ready
for /f "delims=" %%v in ('git -C "%ROOT%." describe --tags --always --dirty 2^>nul') do set "LANTERN_DESCRIBE=%%v"
if not defined LANTERN_DESCRIBE goto :version_ready
if "%LANTERN_DESCRIBE:~0,1%"=="v" (set "LANTERN_VERSION=%LANTERN_DESCRIBE:~1%") else set "LANTERN_VERSION=0.1.0+%LANTERN_DESCRIBE%"
:version_ready
set RCFLAGS=
if defined LANTERN_VERSION (
    set CFLAGS=%CFLAGS% -DLANTERN_VERSION=\"%LANTERN_VERSION%\"
    for /f "tokens=1-3 delims=.-+" %%a in ("%LANTERN_VERSION%") do set "RCFLAGS=/D LANTERN_VERSION_NUMBERS=%%a,%%b,%%c,0"
)
if defined LANTERN_VERSION set RCFLAGS=%RCFLAGS% /D "LANTERN_VERSION_TEXT=\"%LANTERN_VERSION%\""

:: Generators run on every build and rewrite their outputs only when the content changes.
"%CLANG%" %CFLAGS% -fuse-ld=lld "%ROOT%Source\Tools\Codegen.c" -o "%OUT%\Codegen.exe" || exit /b 1
:: With the tests it also fails when Source\Tools\Exceptions.txt allows more than there is.
set CODEGEN_MODE=
if "%TEST%"=="1" set CODEGEN_MODE=tests
"%OUT%\Codegen.exe" "%ROOT%Source" %CODEGEN_MODE% || exit /b 1

if "%ANALYZE%"=="1" (
    "%CLANG%" %CFLAGS% --analyze -Xclang -analyzer-output=text "%ROOT%Source\Unity.c" -o nul || exit /b 1
)

"%CLANG%" -x c++ %CXXFLAGS% -c "%ROOT%Source\Win\WinFontRasterizer.cpp" -o "%OUT%\WinFontRasterizer.obj" || exit /b 1
:: The icon and version details are a resource linked into the executable.
"%RC%" /nologo %RCFLAGS% /fo "%OUT%\Lantern.res" "%ROOT%Source\Resources\Lantern.rc" || exit /b 1
"%CLANG%" %CFLAGS% -fuse-ld=lld "%ROOT%Source\Unity.c" "%OUT%\WinFontRasterizer.obj" "%OUT%\Lantern.res" %APP_LINK% -o "%OUT%\Lantern.exe" || exit /b 1

:: The tests keep several program states on the stack at once, more than Windows' default megabyte; Linux gives 8 MB.
if "%TEST%"=="1" (
    "%CLANG%" %CFLAGS% -fuse-ld=lld "%ROOT%Source\Tests\Tests.c" -luser32 -lgdi32 -lshell32 -lole32 -ladvapi32 -lshlwapi -lruntimeobject -lshcore -lversion -lwinmm -lnetapi32 -lmpr -lrstrtmgr -Wl,/STACK:8388608 -o "%OUT%\LanternTests.exe" || exit /b 1
    "%OUT%\LanternTests.exe" || exit /b 1
)

:: install replaces the copy Lantern Setup installed, when there is one; a running copy is moved aside, as Setup does, and goes once nothing runs it.
if "%INSTALL%"=="1" (
    if exist "%LOCALAPPDATA%\Lantern\Lantern.exe" (
        rem A copy moved aside before may still run, so it goes once it no longer does, and this one takes a numbered name meanwhile.
        del "%LOCALAPPDATA%\Lantern\Lantern.old.exe" "%LOCALAPPDATA%\Lantern\Lantern.old-*.exe" >nul 2>nul
        if exist "%LOCALAPPDATA%\Lantern\Lantern.old.exe" (
            move /y "%LOCALAPPDATA%\Lantern\Lantern.exe" "%LOCALAPPDATA%\Lantern\Lantern.old-%RANDOM%%RANDOM%.exe" >nul || exit /b 1
        ) else (
            move /y "%LOCALAPPDATA%\Lantern\Lantern.exe" "%LOCALAPPDATA%\Lantern\Lantern.old.exe" >nul || exit /b 1
        )
        copy /y "%OUT%\Lantern.exe" "%LOCALAPPDATA%\Lantern\Lantern.exe" >nul || exit /b 1
        echo Installed to %LOCALAPPDATA%\Lantern
    ) else (
        echo Not installed: run Lantern Setup first
    )
)
