@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 goto nocmake
where git >nul 2>nul
if errorlevel 1 goto nogit

echo === Preparo il progetto, la prima volta scarica JUCE e ci vuole qualche minuto ===
cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto fail

echo === Compilo ===
cmake --build build --config Release
if errorlevel 1 goto fail

set SRC=build\StepMatrix_artefacts\Release\VST3\StepMatrix.vst3
set DST=%CommonProgramFiles%\VST3\StepMatrix.vst3
xcopy /E /I /Y "%SRC%" "%DST%" >nul
if errorlevel 1 goto nocopy
echo.
echo FATTO. Plugin installato in: %DST%
echo Ora apri FL Studio: Options, Manage plugins, Find plugins.
pause
exit /b 0

:nocopy
echo.
echo Compilato, ma non riesco a copiare in Program Files.
echo Chiudi, fai clic destro su build.bat e scegli Esegui come amministratore.
echo Oppure copia a mano la cartella: %SRC%
echo dentro: %CommonProgramFiles%\VST3
pause
exit /b 0

:nocmake
echo CMake non trovato. Installalo da cmake.org con "Add to PATH" e riprova.
pause
exit /b 1

:nogit
echo Git non trovato. Installalo da git-scm.com e riprova.
pause
exit /b 1

:fail
echo.
echo ERRORE. Fai uno screenshot di questa finestra e mandamelo.
pause
exit /b 1
