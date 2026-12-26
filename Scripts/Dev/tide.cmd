@echo off
rem Build, test and check tools. See AGENTS.md
setlocal
set PYTHONUTF8=1
set "PY=%TIDE_PYTHON%"
if not defined PY if exist "%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" set "PY=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if not defined PY set "PY=python"
"%PY%" "%~dp0tide.py" %*
exit /b %errorlevel%
