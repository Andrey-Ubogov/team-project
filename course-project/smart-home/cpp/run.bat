@echo off
chcp 65001 > nul
if not exist smart_home_cpp.exe (
    call build_msvc.bat
)
smart_home_cpp.exe %*
