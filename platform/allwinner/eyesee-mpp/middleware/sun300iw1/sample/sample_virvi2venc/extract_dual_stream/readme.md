extrace_dual_stream：用来演示MJPEG双码流封装功能，通过将sample_virvi2venc录制生成的MJPEG流解析提取第二路插入的码流。
使用方法：
1. 将sample_virvi2venc.conf中enable_mjpeg_insert_dual_stream参数配置为1，并将video_encoder参数配置为"MJPEG"
2. 运行sample_virvi2venc生成test.raw
3. 编译extrac_dual_stream.c
4. 在当前环境创建 jpg文件夹
5. ./extract_dual_stream test.raw(test.raw为sample_virvi2venc录制生成的mjpeg流)
6. 解析的第二路码流文件为dual_stream.raw，同时也将test.raw拆分为单帧MJPEG图片到jpg文件夹。

```
test@test:~/test$ ls
extrace_dual_stream.c  test.raw
test@test:~/test$ gcc -o extrace_dual_stream extrace_dual_stream.c
test@test:~/test$ mkdir jpg
test@test:~/test$ ./extrace_dual_stream test.raw
test@test:~/test$ ls
dual_stream.raw  extrace_dual_stream  extrace_dual_stream.c  jpg  test.raw
test@test:~/test$ ll dual_stream.raw
-rw-rw-r-- 1 test test 524585 Jul 22 20:14 dual_stream.raw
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
