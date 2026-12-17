@echo off
rem Skerb Reader: make the cover pictures on this PC, onto the reader's SD card.
rem Put the SD card in, double-click this file, and type the card's drive letter.
setlocal
set /p CARD=SD card drive letter (for example E): 
if "%CARD%"=="" goto :eof
py -m pip show pillow >nul 2>&1 || py -m pip install --user pillow
py "%~dp0make_reader_covers.py" %CARD%:\
pause
