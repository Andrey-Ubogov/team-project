@echo off
chcp 65001 > nul
if not exist SmartHomeSimulator.dll (
    powershell -ExecutionPolicy Bypass -File build_roslyn.ps1
)
dotnet SmartHomeSimulator.dll %*
