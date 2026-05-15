@echo off
set curdir=%~dp0
SET input=input.h265
SET output=output.h265

echo convert start!
if exist %output% (
	del %output%
)
if not exist %input% (
	echo ERROR:input.h265 does not exist!
	pause
	exit
)

cd %curdir%lib\

@if exist test.h264 del test.h264

mp4toh264.exe ..\input.h265 ..\output.h265

cd %curdir%

echo convert end!
pause
