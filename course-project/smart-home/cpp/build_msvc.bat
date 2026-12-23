@echo off
chcp 65001 > nul
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" > nul
cl /nologo /std:c++20 /EHsc /utf-8 /W4 src\base_device.cpp src\sensor.cpp src\actuator.cpp src\room.cpp src\scenario.cpp src\smart_hub.cpp src\house.cpp src\simulator_app.cpp src\main.cpp /Fe:smart_home_cpp.exe
if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%
del /q *.obj 2>nul
echo Build succeeded: smart_home_cpp.exe
