sample_vdecsoft测试流程：
	连续解码h264裸码流，然后保存为yuv格式文件。

读取测试参数的流程：
	sample提供了sample_vdecsoft.conf，测试参数包括：原文件路径(h264_vbs_path\h264_len_path)和目标文件路径(yuv_file_path)。
	注意：
	1.h264裸码流解码：
	源文件须包含两个，一个为裸码流文件，另一个为裸码流进行索引大小的文件。参考目录中的文件vbs.h264和vbs.len，其中后个文件中专门用于存放前者文件中每贞裸码流大小的描述。
	（h264裸码流文件须以是spspps开头，然后再跟IDR侦，接下来再跟p桢图像）
	然后按照参数运行测试。

从命令行启动sample_vdecsoft的指令：
	./sample_vdecsoft -path /mnt/extsd/sample_vdecsoft.conf
	"-path /mnt/extsd/sample_vdecsoft.conf"指定了测试参数配置文件的路径。

测试参数的说明：
(1)vdecoder_format：指定解码格式，仅支持h264。
(2)yuv_file_path：指定解码后生成的yuv文件的路径。

(3)h264_vbs_path：指定原264裸码流路径。
(4)h264_len_path：指定原264裸码流祯大小描述文件路径。