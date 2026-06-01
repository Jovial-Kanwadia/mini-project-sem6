@echo off
if not exist w:\build mkdir w:\build
pushd w:\build

set CommonCompilerFlags=-Od -nologo -FC -WX -W4 -wd4201 -wd4100 -wd4505 -wd4189 -wd4457 -wd4456 -wd4819 -MTd -Oi -GR- -Gm- -EHa- -Zi -DENGINE_SLOW=1 -DENGINE_INTERNAL=1 -DENGINE_WIN32=1 -I../game_engine/profiler
set CommonLinkerFlags=-incremental:no -opt:ref user32.lib gdi32.lib winmm.lib

rem 32-bit build
rem cl %CommonCompilerFlags% w:\game_engine\code\platform_win32.cpp /link -subsystem:windows,5.1 %CommonLinkerFlags%

rem 64-bit build
del *.pdb > NUL 2> NUL
REM Optimization switches: /O2 /Oi /fp:fast
cl %CommonCompilerFlags% -Fmplatform_win32.map w:\game_engine\code\platform_win32.cpp /link %CommonLinkerFlags%
echo Build Lock > lock.tmp
cl %CommonCompilerFlags% -Fmcore.map w:\game_engine\code\core.cpp -LD /link -EXPORT:GameUpdateVideo -EXPORT:GameUpdateAudio -incremental:no -PDB:engine_pdb_%random%.pdb
del lock.tmp
popd
