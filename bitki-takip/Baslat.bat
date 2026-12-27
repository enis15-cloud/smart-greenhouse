@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (
  echo Python bulunamadi. python.org adresinden kurup "Add to PATH" kutusunu isaretle.
  pause
  exit /b
)
py -m pip install -q -r requirements.txt
py bitki_takip.py
pause
