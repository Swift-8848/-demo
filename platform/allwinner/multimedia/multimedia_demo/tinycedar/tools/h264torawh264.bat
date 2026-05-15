@echo off
set curdir=%~dp0
SET input=input.h264
SET output=output.h264

echo convert start!
if exist %output% (
	del %output%
)
if not exist %input% (
	echo ERROR:input.h264 does not exist!
	pause
	exit
)

cd %curdir%lib\

mp4toh264.exe ..\input.h264 ..\output.h264

cd %curdir%

echo convert end!
pause
