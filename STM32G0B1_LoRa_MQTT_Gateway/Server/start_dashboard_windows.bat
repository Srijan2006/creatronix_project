@echo off
cd /d "%~dp0\.."
python -m pip install -r Server\requirements.txt
python Server\dashboard.py
pause
