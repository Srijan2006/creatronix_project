@echo off
cd /d "%~dp0\.."
python Demo\simulate_gateway.py --period 15
pause
