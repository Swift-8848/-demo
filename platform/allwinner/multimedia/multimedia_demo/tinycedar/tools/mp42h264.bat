@echo off
set curdir=%~dp0
SET input=input.mp4
SET output=output.h264

echo convert start!
if exist %output% (
	del %output%
)
if not exist %input% (
	echo ERROR:input.mp4 does not exist!
	pause
	exit
)

cd %curdir%lib\

if exist test.h264 del test.h264

ffmpeg.exe -loglevel 1 -i ..\input.mp4 -codec copy -bsf: h264_mp4toannexb -f h264 test2.h264
ffmpeg.exe -loglevel 1 -i ..\input.mp4 -vcodec h264 test1.h264
mp4toh264.exe test1.h264 ..\output1.h264
mp4toh264.exe test2.h264 ..\output2.h264

if exist test1.h264 del test1.h264
if exist test2.h264 del test2.h264

cd %curdir%

echo convert end!
pause
