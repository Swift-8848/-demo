sample_identifyQRCode测试流程：
         演示识别二维码功能，若是wifi 配网二维码，会去执行对应的wifi 配网操作

如果想指定conf文件，则如下操作：
读取测试参数的流程：
         sample提供了sample_identifyQRCode.conf，测试参数都写在该文件中。
启动sample_identifyQRCode时，在命令行参数中给出sample_identifyQRCode.conf的具体路径，sample_identifyQRCode会读取sample_identifyQRCode.conf，完成参数解析。
然后按照参数运行测试。
         从命令行启动sample_identifyQRCode的指令：
        ./sample_identifyQRCode -path ./sample_identifyQRCode.conf
        "-path ./sample_identifyQRCode.conf"指定了测试参数配置文件的路径。


测试参数的说明：
dev_num: 指定VI Dev设备节点 
src_width: 指定camera采集的图像宽度
src_height: 指定camera采集的图像高度
frame_rate: 指定camera采集图像的帧率
src_format: 指定camera采集图像像素格式
color_space：指定颜色空间类型
drop_frm_num：指定VIPP丢帧的帧数

store_dir:存储路径
test_duration:测试时间
