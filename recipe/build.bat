@echo on

:: The executable loads its DLLs from its own directory: the bundle is installed whole, in a
:: directory of its own (copied to Library\bin, its runtime DLLs would clash with those of
:: other packages), and Library\bin\packmol.exe is a launcher that runs it.
set "SRC=bundle"
if not exist "%SRC%\bin\packmol.exe" (
    for /d %%d in (bundle\packmol-*) do set "SRC=%%d"
)
if not exist "%SRC%\bin\packmol.exe" exit 1

mkdir "%LIBRARY_PREFIX%\lib\packmol"
if errorlevel 1 exit 1
xcopy /E /I /Y /Q "%SRC%\bin" "%LIBRARY_PREFIX%\lib\packmol\bin"
if errorlevel 1 exit 1
xcopy /E /I /Y /Q "%SRC%\share" "%LIBRARY_PREFIX%\lib\packmol\share"
if errorlevel 1 exit 1

cl /nologo /O2 /W3 /DUNICODE /D_UNICODE "%RECIPE_DIR%\launcher.c" /Fe:packmol.exe
if errorlevel 1 exit 1
copy /Y packmol.exe "%LIBRARY_BIN%\packmol.exe"
if errorlevel 1 exit 1
