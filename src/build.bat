@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\build\release
set OUT=..\build\winmm.dll
if not exist ..\build mkdir ..\build
if not exist %O% mkdir %O%
set MH=minhook\src\buffer.c minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde32.c
if exist silverjp.rc (rc /nologo /fo %O%\silverjp.res silverjp.rc || exit /b 1) else (echo. > nul)
set RES=
if exist %O%\silverjp.res set RES=%O%\silverjp.res
cl /nologo /O2 /arch:IA32 /MT /W3 /utf-8 /LD /D_CRT_SECURE_NO_WARNINGS /Fo%O%\ proxy.c silverjp.c font.c text.c movie.c map.c %MH% %RES% /Fe%OUT% /link /DEF:winmm.def kernel32.lib user32.lib gdi32.lib || exit /b 1
