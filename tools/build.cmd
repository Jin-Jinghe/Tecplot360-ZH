@echo off
setlocal
if "%~2"=="" (
  echo Usage: tools\build.cmd "Tecplot root" "Qt 5.15.2 msvc2019_64 root"
  exit /b 2
)
set "TEC=%~f1"
set "QT=%~f2"
if not exist "%TEC%\lib\tpsdkbase.lib" exit /b 3
if not exist "%QT%\include\QtWidgets\QApplication" exit /b 4
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
  echo Run this file in an x64 Native Tools Command Prompt.
  exit /b 5
)
pushd "%~dp0.." || exit /b 6
if not exist build mkdir build
pushd build || exit /b 7
cl.exe /nologo /utf-8 /std:c++17 /EHsc /O2 /W3 /MD /LD /DQT_NO_DEBUG /DQT_NO_KEYWORDS /I"%QT%\include" /I"%QT%\include\QtCore" /I"%QT%\include\QtGui" /I"%QT%\include\QtWidgets" ..\src\2025R2\language.cpp /link /OUT:language.dll /LIBPATH:"%TEC%\lib" /LIBPATH:"%QT%\lib" Qt5Widgets.lib Qt5Gui.lib Qt5Core.lib tpsdkbase.lib tp360event.lib tp360addonuiaction.lib user32.lib version.lib
if errorlevel 1 goto fail
cl.exe /nologo /utf-8 /std:c++17 /EHsc /O2 /W3 /MD /LD ..\src\2025R2\TecKeyList.cpp /link /OUT:TecKeyList.dll /LIBPATH:"%TEC%\lib" tpsdkbase.lib user32.lib
if errorlevel 1 goto fail
popd
popd
exit /b 0
:fail
popd
popd
exit /b 1
