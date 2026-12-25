@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /std:c++17 /O2 /MT /W4 /LD KeepInventoryOpen.cpp /Fe:..\KeepInventoryOpen.asi /link /NOIMPLIB /NOEXP user32.lib
cl /nologo /O2 /MT /W4 /LD Food.cpp /Fe:..\KeepInventoryOpen_Food.asi /link /NOIMPLIB /NOEXP
if exist test_food.cpp cl /nologo /std:c++17 /W4 /EHsc test_food.cpp /Fe:test_food.exe
if exist test_logic.cpp cl /nologo /std:c++17 /W4 /EHsc test_logic.cpp /Fe:test_logic.exe
if exist test_pad.cpp cl /nologo /std:c++17 /W4 /EHsc test_pad.cpp /Fe:test_pad.exe
del *.obj
