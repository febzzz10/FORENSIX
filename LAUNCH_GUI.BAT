@echo off
REM =========================================================================
REM FORENSIX v1.1-gui -- Desktop Forensic Workbench Launcher
REM Starts the zero-dependency Python 3 stdlib server on 127.0.0.1:8765
REM and opens Microsoft Edge or Chrome in standalone desktop --app mode.
REM =========================================================================

setlocal
set "PORT=8765"
set "URL=http://127.0.0.1:%PORT%"

echo [FORENSIX-GUI] Stopping any previous Workbench server instance...
powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='python.exe'\" | Where-Object { $_.CommandLine -like '*GUI\SERVER.PY*' } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }" >nul 2>&1

echo [FORENSIX-GUI] Starting local Forensic Workbench server on %URL%...
start "FORENSIX Workbench Server" /min python "%~dp0GUI\SERVER.PY" --host 127.0.0.1 --port %PORT%

REM Brief wait for local HTTP listener
ping -n 2 127.0.0.1 >nul

REM Launch Edge or Chrome in standalone native desktop app window
if exist "%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" (
    start "" "%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe" --app=%URL% --window-size=1360,860
    goto done
)
if exist "%ProgramFiles%\Microsoft\Edge\Application\msedge.exe" (
    start "" "%ProgramFiles%\Microsoft\Edge\Application\msedge.exe" --app=%URL% --window-size=1360,860
    goto done
)
if exist "%ProgramFiles%\Google\Chrome\Application\chrome.exe" (
    start "" "%ProgramFiles%\Google\Chrome\Application\chrome.exe" --app=%URL% --window-size=1360,860
    goto done
)
if exist "%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe" (
    start "" "%ProgramFiles(x86)%\Google\Chrome\Application\chrome.exe" --app=%URL% --window-size=1360,860
    goto done
)

REM Fallback to default Windows browser
start "" %URL%

:done
echo [FORENSIX-GUI] Desktop Workbench launched. Close the minimized server window to stop.
endlocal
