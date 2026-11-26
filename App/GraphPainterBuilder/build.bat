@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

set "QMAKE_PATH_LIST="
set "G_PLUS_PLUS_PATH_LIST="

set PROJECT_NAME=GraphPainterBuilder

set PROJECT_DIR=%cd%
set ROOT_DIR=%cd%\..\..
set WORK_DIR=%ROOT_DIR%\..
set BIN_DIR=%WORK_DIR%\BIN\%PROJECT_NAME%
set BUILD_DIR=%WORK_DIR%\build


set PATH=C:\WINDOWS\system32;C:\WINDOWS;

::Поиск qmake
call :qt_search "qmake" QMAKE_PATH_LIST
if not defined QMAKE_PATH_LIST  (
	echo "qmake not found"
	exit /b 1
)

::Поиск g++
call :qt_search "g++" G_PLUS_PLUS_PATH_LIST
if not defined G_PLUS_PLUS_PATH_LIST  (
	echo "g++ not found"
	exit /b 1
)
::Заменить точку с запятой на пробел
set "QMAKE_PATH_LIST="%QMAKE_PATH_LIST:;=" "%""
set "G_PLUS_PLUS_PATH_LIST="%G_PLUS_PLUS_PATH_LIST:;=" "%""

echo.
echo Select the qmake path:

set /a n=0
set "choice="
::Вывод списка путей qmake
for %%i in (%QMAKE_PATH_LIST%) do (

    if not "%%~i"=="" (
        set /a n+=1
		set "qpath[!n!]=%%~i"
        echo !n!. %%~i
    )
)
::Выбор qmake
:qmake_ask
::Выбор номера из списка
set /p choice=Enter the number (1-%n%):

if not defined qpath[%choice%] (
	echo Incorrect number. Please try again
	goto qmake_ask
)
::Извлечь директорию qmake
set qdir=!qpath[%choice%]!
for %%i in (%qdir%) do (
	set "qdir=%%~dpi"
)
set PATH=%PATH%%qdir%;

echo.
echo Select the g++ path:

set /a n=0
set "choice="
::Вывод списка путей g++
for %%i in (%G_PLUS_PLUS_PATH_LIST%) do (

    if not "%%~i"=="" (
        set /a n+=1
		set "gdir[!n!]=%%~i"
        echo !n!. %%~i
    )
)
::Выбор g++
:g_plus_plus_ask
::Выбор номера из списка
set /p choice=Enter the number (1-%n%):

if not defined gdir[%choice%] (
	echo Incorrect number. Please try again
	goto g_plus_plus_ask
)
::Извлечь директорию g++
set gdir=!gdir[%choice%]!
for %%i in (%gdir%) do (
	set "gdir=%%~dpi"
)
set PATH=%PATH%%gdir%;
echo. 

qmake -v
g++ -v

rmdir /S /Q %BIN_DIR%

cmd /c mingw32-make.exe clean -j8
cmd /c qmake && mingw32-make -j16

if %errorlevel% NEQ 0 (
	echo Build error %errorlevel%
	exit /b 1
)

cd %BIN_DIR%

cmd /c windeployqt %PROJECT_NAME%.exe --no-translations --no-quick-import --no-patchqt --no-system-d3d-compiler --no-opengl-sw

if %errorlevel% NEQ 0 (
	echo Deploy error %errorlevel%
	exit /b 1
)

rmdir /S /Q %BUILD_DIR%
echo Successful build

exit /b 0

:qt_search

set "LST="

echo Search %~1...

::Поиск в стандартных директориях (C:\Qt, D:\Qt и Program Files)
for %%D in ("C:\Qt" "%ProgramFiles%\Qt" "%ProgramFiles(x86)%\Qt") do (
    if exist "%%~D" (
        for /f "delims=" %%f in ('dir /b /s "%%~D\%~1.exe" 2^>nul') do (
			if defined LST (
				set "LST=!LST!;%%f"
			) else (
				set "LST=%%f"
			)
        )
    )
)

if defined LST (
    set "%~2=!LST!"
	exit /b 0
)


exit /b 1

endlocal