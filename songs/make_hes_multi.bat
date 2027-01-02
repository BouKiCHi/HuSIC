@echo off
rem Compatibility alias for the original shared-definition multi-song mode.
call "%~dp0make_hes_share.bat" %*
exit /b %errorlevel%
