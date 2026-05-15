demo_mjpeg_dual_stream: 演示MJPEG双码流封装功能。将h264/h265码流插入mjpeg图片中，生成后缀名为.raw的mjpeg裸码流。

extract_dual_stream编译的程序可以从mjpeg裸码流文件中提取jpg图片和h264/h265码流。
建议在PC上编译extract_dual_stream，生成的程序在PC上运行速度更快。

把extract_dual_stream目录复制到PC上(建议ubuntu系统，windows也可以)，以ubuntu为例，编译生成可执行程序：
`gcc -o extract_dual_stream extract_dual_stream.c`。

在当前环境创建jpg文件夹
./extract_dual_stream test.raw(test.raw为demo_mjpeg_dual_stream录制生成的mjpeg裸码流)
解析的第二路码流文件为sub_stream.raw，同时也将test.raw拆分为单帧MJPEG图片到jpg文件夹。

demo_mjpeg_dual_stream.conf中可以配置保存h264裸码流为sub.raw，可以将sub_stream.raw和sub.raw比较，正常情况下应该完全一样。


```
test@test:~/test$ ls
extract_dual_stream.c  test.raw
test@test:~/test$ gcc -o extract_dual_stream extract_dual_stream.c
test@test:~/test$ mkdir jpg
test@test:~/test$ ./extract_dual_stream test.raw
test@test:~/test$ ls
sub_stream.raw  extract_dual_stream  extract_dual_stream.c  jpg  test.raw
test@test:~/test$ ll sub_stream.raw
-rw-rw-r-- 1 test test 524585 Jul 22 20:14 sub_stream.raw
test@test:~/test$ ll jpg/
total 25872
drwxrwxr-x 2 test test    4096 Jul 22 20:14 ./
drwxrwxr-x 3 test test    4096 Jul 22 20:14 ../
-rw-rw-r-- 1 test test   23561 Jul 22 20:14 0000.jpg
-rw-rw-r-- 1 test test   69460 Jul 22 20:14 0001.jpg
-rw-rw-r-- 1 test test   96653 Jul 22 20:14 0002.jpg
-rw-rw-r-- 1 test test   64591 Jul 22 20:14 0003.jpg
-rw-rw-r-- 1 test test   59837 Jul 22 20:14 0004.jpg
```

