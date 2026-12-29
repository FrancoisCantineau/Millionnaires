@echo off
rem Lance les tests automatiques du jeu (voir README.md). Un double-clic suffit.
setlocal
chcp 65001 >nul
set "PY="
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.7" /v InstalledDirectory /reg:64 2^>nul ^| find "InstalledDirectory"') do set "PY=%%B\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if defined UE_ROOT set "PY=%UE_ROOT%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if not exist "%PY%" set "PY=python"
"%PY%" "%~dp0run_game_tests.py" %*
set "CODE=%ERRORLEVEL%"
rem La fenêtre reste ouverte deux minutes après un double-clic. Une touche la ferme.
echo %CMDCMDLINE% | find /i "/c" >nul && timeout /t 120 2>nul
exit /b %CODE%
