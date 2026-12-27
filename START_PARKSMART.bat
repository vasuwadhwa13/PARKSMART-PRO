@echo off
setlocal
cd /d "%~dp0backend"
echo ==========================================
echo       PARKSMART PRO - BUILD AND RUN
echo ==========================================
taskkill /F /IM parksmart.exe >nul 2>nul
where gcc >nul 2>nul
if errorlevel 1 (
  echo GCC was not found. Install MSYS2 UCRT64 and add C:\msys64\ucrt64\bin to PATH.
  pause
  exit /b 1
)
gcc -std=c11 -Wall -Wextra -O2 main.c parking.c server.c -o parksmart.exe -lws2_32
if errorlevel 1 (
  echo Build failed. Check compiler errors above.
  pause
  exit /b 1
)
start "PARKSMART PRO C SERVER" /D "%~dp0backend" parksmart.exe
timeout /t 2 >nul
start "" "%~dp0frontend\index.html"
echo Dashboard opened. Keep the C server window running.
echo If the page shows "Failed to fetch", check the server terminal.
echo The API must be listening at http://localhost:8080/api/
