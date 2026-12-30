@echo off
setlocal

:: Test encrypt/decrypt, including -key and -ext options.
::   do-test.bat [path-to-llbin22.exe]
:: Exit status is 0 if all tests pass, else 1.

cd /d "%~dp0"
set "llbin22=%~dp0llbin22-ms\x64\Release\llbin22.exe"
if not "%~1"=="" set "llbin22=%~f1"
set "org=%~dp0test-org"
set "run=%~dp0test-run"
set failCnt=0

if not exist "%llbin22%" (
  echo ERROR - program not found: %llbin22%
  exit /b 1
)
if not exist "%org%\test.csh" (
  echo ERROR - missing %org%, unzip test-org.zip
  exit /b 1
)

echo Testing %llbin22%
if exist "%run%" rmdir /s /q "%run%"
mkdir "%run%"
if not exist "%run%" (
  echo ERROR - unable to create %run%
  exit /b 1
)
cd /d "%run%"

for %%d in (nokey hello world ext wrongkey missingkey) do (
  mkdir %%d
  copy /y "%org%\test.*" %%d > nul
)

"%llbin22%" -encrypt nokey >> log.txt 2>&1
"%llbin22%" -key=hello -encrypt hello >> log.txt 2>&1
"%llbin22%" -key=world -encrypt world >> log.txt 2>&1
"%llbin22%" -key=hello -ext=.hello -encrypt ext >> log.txt 2>&1
"%llbin22%" -key=hello -encrypt wrongkey >> log.txt 2>&1
"%llbin22%" -key=hello -encrypt missingkey >> log.txt 2>&1

echo --- Files are renamed to the encrypted extension
call :renamed nokey b22
call :renamed hello b22
call :renamed world b22
call :renamed ext hello

echo --- Key changes the encrypted data
call :differ nokey hello
call :differ nokey world
call :differ hello world

"%llbin22%" -decrypt nokey >> log.txt 2>&1
"%llbin22%" -key=hello -decrypt hello >> log.txt 2>&1
"%llbin22%" -key=world -decrypt world >> log.txt 2>&1
"%llbin22%" -key=hello -ext=.hello -decrypt ext >> log.txt 2>&1
"%llbin22%" -key=world -decrypt wrongkey >> log.txt 2>&1
"%llbin22%" -decrypt missingkey >> log.txt 2>&1

echo --- Decrypt restores original with same key
call :same nokey
call :same hello
call :same world
call :same ext

echo --- Decrypt does not restore with wrong or missing key
call :differ "%org%" wrongkey
call :differ "%org%" missingkey

echo --- File size changes the key stream
:: a and b start with the same data but differ in size.
:: fc /b lists each differing byte by offset, so look for the first byte.
:: Without a key the first byte must encrypt the same.
for %%d in (size sizenokey) do (
  mkdir %%d
  copy /y "%org%\test.csh" %%d\a.csh > nul
  copy /y /b "%org%\test.csh"+"%org%\test.csv" %%d\b.csh > nul
)
copy /y size\b.csh sizeb.org > nul
"%llbin22%" -key=hello -encrypt size >> log.txt 2>&1
"%llbin22%" -encrypt sizenokey >> log.txt 2>&1
set bad=0
fc /b size\a.hct.b22 size\b.hct.b22 2>&1 | findstr /b "00000000:" > nul
if errorlevel 1 set bad=1
if not exist sizenokey\a.hct.b22 set bad=1
if not exist sizenokey\b.hct.b22 set bad=1
fc /b sizenokey\a.hct.b22 sizenokey\b.hct.b22 2>&1 | findstr /b "00000000:" > nul
if not errorlevel 1 set bad=1
"%llbin22%" -key=hello -decrypt size >> log.txt 2>&1
call :sameFile "%org%\test.csh" size\a.csh
call :sameFile sizeb.org size\b.csh
call :report size

echo --- Encrypt and hide together with a text key
for %%d in (hide hidewrong) do (
  mkdir %%d
  copy /y "%org%\test.*" %%d > nul
  "%llbin22%" "-key=hello World" -encrypt -hide %%d >> log.txt 2>&1
)
set bad=0
if exist hide\test.* set bad=1
if not exist hide\#_*.b22 set bad=1
call :report hidden
"%llbin22%" "-key=hello World" -decrypt -unhide hide >> log.txt 2>&1
call :same hide
dir /b hidewrong > before.txt
"%llbin22%" -key=wrong -decrypt -unhide hidewrong >> log.txt 2>&1
dir /b hidewrong > after.txt
set bad=0
call :sameFile before.txt after.txt
call :report wrong key refused

echo --- Uppercase extension is restored
mkdir upper
copy /y "%org%\test.csh" upper\BIG.CSH > nul
copy /y "%org%\test.html" upper\BIG.HTML > nul
"%llbin22%" -key=hello -encrypt upper >> log.txt 2>&1
set bad=0
if not exist upper\*.b22 set bad=1
"%llbin22%" -key=hello -decrypt upper >> log.txt 2>&1
call :sameFile "%org%\test.csh" upper\BIG.csh
call :sameFile "%org%\test.html" upper\BIG.html
call :report upper

cd /d "%~dp0"
echo.
if not %failCnt%==0 (
  echo FAILED %failCnt% tests, see %run%
  exit /b 1
)
rmdir /s /q "%run%"
echo All tests passed
exit /b 0

:: ---- %1=directory %2=extension, every original must have been renamed
:renamed
set bad=0
for %%f in ("%org%\test.*") do if exist "%~1\%%~nxf" set bad=1
if not exist "%~1\*.%~2" set bad=1
goto report

:: ---- %1 and %2 directories, every file must exist in both and differ
:differ
set bad=0
for %%f in ("%~1\test.*") do call :differFile "%%f" "%~2\%%~nxf"
goto report

:differFile
if not exist "%~2" set bad=1
fc /b "%~1" "%~2" > nul 2>&1
if not errorlevel 1 set bad=1
exit /b 0

:: ---- %1=directory, every file must match original
:same
set bad=0
for %%f in ("%org%\test.*") do call :sameFile "%%f" "%~1\%%~nxf"
goto report

:sameFile
fc /b "%~1" "%~2" > nul 2>&1
if errorlevel 1 set bad=1
exit /b 0

:report
if %bad%==0 (
  echo   pass  %*
) else (
  echo   FAIL  %*
  set /a failCnt+=1
)
exit /b 0
