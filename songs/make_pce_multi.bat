@echo off
rem Compatibility alias for the original shared-definition multi-song mode.
call "%~dp0make_pce_share.bat" %*
exit /b %errorlevel%
