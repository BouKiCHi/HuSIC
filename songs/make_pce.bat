@echo off
setlocal
if "%~1"=="" (
  echo Usage: %~nx0 first.mml [second.mml ...]
  echo        %~nx0 first.mml DEBUG
  exit /b 1
)
rem Multiple inputs use separate song-local definitions by default.
if "%~2"=="" goto single
if /i "%~2"=="DEBUG" goto single
call "%~dp0make_pce_multi_isolated.bat" %*
exit /b %errorlevel%

:single
set "TOP_DIR=%~dp0.."
set "PCE_INCLUDE=%TOP_DIR%\;%TOP_DIR%\hescode\;%TOP_DIR%\include\pce"
set "INPUT=%~1"
if not exist "%INPUT%" set "INPUT=%~dpn1.mml"
set "OUTPUT=%~n1.pce"
"%TOP_DIR%\bin\hmckc.exe" -i "%INPUT%"
if errorlevel 1 exit /b 1
set "ASMBASE=makepce"
set "OWN_ASM="
rem Never overwrite a pre-existing PCE (it may be another song's ROM).
if /i "%OUTPUT%"=="%ASMBASE%.pce" goto choose_asm
if exist "%ASMBASE%.pce" goto choose_asm
goto assemble

:choose_asm
set "ASMBASE=makepce_%RANDOM%_%RANDOM%"
if /i "%OUTPUT%"=="%ASMBASE%.pce" goto choose_asm
if exist "%ASMBASE%.s" goto choose_asm
if exist "%ASMBASE%.pce" goto choose_asm
if exist "%ASMBASE%.lst" goto choose_asm
if exist "%ASMBASE%.sym" goto choose_asm
if exist "%ASMBASE%.log" goto choose_asm
copy /y "%TOP_DIR%\hescode\makepce.s" "%ASMBASE%.s" >nul
if errorlevel 1 exit /b 1
set "OWN_ASM=1"

:assemble
"%TOP_DIR%\bin\pceas.exe" -raw %ASMBASE%.s > %ASMBASE%.log 2>&1
set "ASSEMBLER_STATUS=%errorlevel%"
if defined OWN_ASM del /q "%ASMBASE%.s"
type %ASMBASE%.log
if not "%ASSEMBLER_STATUS%"=="0" exit /b 1
findstr /c:"error(s)" %ASMBASE%.log >nul && exit /b 1
if not exist %ASMBASE%.pce exit /b 1
copy /y %ASMBASE%.pce "%OUTPUT%" >nul
if errorlevel 1 exit /b 1
if /i "%~2"=="DEBUG" (
  echo DEBUG mode: %ASMBASE%.pce, %ASMBASE%.lst, %ASMBASE%.sym
  exit /b 0
)
del /q %ASMBASE%.pce %ASMBASE%.sym %ASMBASE%.lst %ASMBASE%.log define.inc effect.h "%~dpn1.h"
echo Created %OUTPUT%
exit /b 0
