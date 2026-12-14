@echo off
cd /d "%~dp0"
docker compose up -d
if errorlevel 1 echo Failed to start Mosquitto. Check Docker Desktop and Compose.
pause
