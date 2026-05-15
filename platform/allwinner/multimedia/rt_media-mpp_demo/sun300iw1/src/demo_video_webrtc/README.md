
# 一、demo_video_webrtc简介

demo_video_webrtc是一个基于`libpeer`实现的`webrtc`应用。

libpeer是一个使用C语言编写的WebRTC库，其基础架构依赖于BSD套接字，旨在为IoT和嵌入式设备提供稳定的视频和音频流共享。作为一个跨平台的库，libpeer特别适合那些需要高效音频/视频传输的设备，通过 libpeer开发者可以轻松实现流媒体音视频解决方案。

libpeer 杰出的功能使其在物联网领域尤为重要。以下是一些核心功能：
- 音视频编解码：支持多种常用的编解码器，包括 H264、G.711 PCM (A-law)、G.711 PCM (µ-law) 和 OPUS。这些编解码器可以满足不同场景对音频和视频质量的要求。
- 数据通道：libpeer 支持数据通道，可以用于发送实时数据。
- STUN/TURN 支持：通过 STUN 和 TURN 服务器，libpeer 能够处理 NAT 穿越问题，使得设备之间能够建立可行的连接。
- IPV4 和 IPV6：无论是 IPv4 还是 IPv6，libpeer 都能良好支持，适应不同网络环境。
- 信令：内置 WHIP 和 MQTT 信令协议，使得连接建立更加顺畅。
依赖库与环境配置

要使用 libpeer，我们需要一些依赖库，包括：
- mbedtls：用于提供 TLS/SSL 功能。
- libsrtp：安全实时传输协议的实现。
- usrsctp：用于支持 SCTP（流控制传输协议）。
- cJSON：用于 JSON 解析。
- coreHTTP、coreMQTT：用于 HTTP 和 MQTT 通信。
确保在你的环境中安装了这些库，当然在demo_video_webrtc这个demo中，已经为用户适配好了对应的环境，可直接快速上手。

# 二、快速上手

需要准备好如下环境：

SDK：Tina 5.0
硬件：V821 perf2b_fastboot开发板套件
其他：
- 能编译SDK、烧录固件的电脑
- 串口调试线
- USB下载线

## 1. make menuconfig配置

需要开启如下配置：

```
PACKAGE_rt_media-mpp_demo //开启mpp的demo
rt_media-mpp_demo_video_webrtc //启用demo_video_webrtc
CONFIG_demo_video_webrtc_autostart //是否使能demo_video_webrtc开机自启
```

如需要体验demo_video_webrtc中的AI大模型交互，可以继续开启以下配置：

```
CONFIG_demo_video_webrtc_ai_lm //是否使能demo_video_webrtc上的AI大模型交互功能
```

## 2. 开发板运行demo_video_webrtc

如果设置了demo_video_webrtc的开启自启动运行，但是设备没有连接过wifi的话，demo_video_webrtc将启动失败，有两种解决办法：

1. 修改wifimanager的配置文件，让设备连接指定AP

修改路径录下：

```
diff --git a/v821-perf2b_fastboot/busybox-init-base-files/etc/wifi/wifimg.config b/v821-perf2b_fastboot/busybox-init-base-files/etc/wifi/wifimg.config
index 0e00a9e..5e94a11 100755
--- a/v821-perf2b_fastboot/busybox-init-base-files/etc/wifi/wifimg.config
+++ b/v821-perf2b_fastboot/busybox-init-base-files/etc/wifi/wifimg.config
@@ -43,8 +43,8 @@ hapd_iface_path=/hostapd/sockets
 ##      xrlink os use      ##
 #############################
 xrlink_auto_reconnect=enable
-xrlink_last_connected_ssid=
-xrlink_last_connected_pwd=
-xrlink_last_connected_sec=
+xrlink_last_connected_ssid=AW-PD2-MI-RA72-WPA3
+xrlink_last_connected_pwd=Aa123456
+xrlink_last_connected_sec=WPA3_PSK
 xrlink_last_connected_wep_auth_alg=
 #############################
```

其中各个条目信息如下：

- xrlink_last_connected_ssid:添加路由器名称

- xrlink_last_connected_pwd:添加路由器对应的密码

- xrlink_last_connected_sec:添加路由器的加密类型，可通过手机扫描WiFi查看，一般是`WPA2_PSK`

2. 当第一次运行失败后，使用wifimanager进行连接wifi，会自动保存AP信息，后续再`重启`开发板就会使用保存的联网信息进行联网

第一次连接失败会出现如下信息：

```
WINF: wifi mode sta on success
WWAR: wifi sta disconnect
WINF: Disconnected
WWAR: wifi sta disconnect
WINF: Connected to the AP
WERR: Timeout: Failed to connect to the network within 10 seconds.
[ACT D][ring_buff_stop,193]ring buffer stop enter

[ACT D][ring_buff_stop,204]ring buffer stop quit

[ACT D][ring_buff_deinit,91]enter

WINF: Exit sta mode simple demo
Not network, fast ipc deinit.
WINF: wifi sta connected
ept rpmsg_lp: ioctl CREATE_BUF failed (Bad address)
[lp_rpmsg]: rpmsg_alloc_ept for ept rpmsg_lp (e907_rproc@43030000) failed
warn:demo_video <exit_demo:1462> aw_demo, finish!
```

主要是出现：

```
WERR: Timeout: Failed to connect to the network within 10 seconds.
```

随后使用wifimanager进行连接AP：

```
1. wifi_daemon       //开启wifimanager守护进程
2. wifi -o sta       //开启wifi的station模式
3. wifi -s           //扫描周围的WiFi
4. wifi -c SSID PSK  //连接目标AP，SSID即是路由器名称，PSK即是路由器密码
5. wifi -l           //查看所连接WiFi的信息
6. reboot            //重启设备
```

**看到如下信息，即表示demo_video_webrtc在设备上运行成功**

```
open https://rtpeer.allwinnertech.com:8443/lowpower, deviceId:133
INFO:create IPv4 UDP socket: 11
INFO:Datachannel allocates heap size: 153600
INFO:Audio allocates heap size: 332800
INFO:Video allocates heap size: 665600
INFO:Resolved rtpeer.allwinnertech.com -> 221.4.213.86
INFO:Connecting to server: 221.4.213.86:8883
INFO:Server is connected
INFO:start to handshake
INFO:handshake success
INFO:MQTT_Connect succeeded.
```

3. 已有配置信息，但是自启动demo_video_webrtc超时，此时希望手动运行demo_video_webrtc

在已经有路由器配置信息后，希望手动运行demo_video_webrtc，可以在perf2b_fastboot开发板执行如下路径的脚本：

```
etc/media/rtc_init.sh
```

不确定是否有wifi配置信息，可以通过`cat etc/wifi/wifimg.config`查看，路由器配置信息在文件末尾。
如果没有配置信息，请参考上一点使用wifimanager连接wifi。

如果使用了wifimanager连接上wifi后，通过手动执行`etc/media/rtc_init.sh`,需要结束wifimanager的后台程序`wifi_daemon`，不然与demo_video_webrtc中调用wifimanager的库会冲突，所以最好还是连上wifi后重启，让demo_video_webrtc自动运行。

**注意： 如果已有配置信息，但是自启动demo_video_webrtc超时，可能当前wifi环境不佳，最好考虑切换网络进行测试。**

## 3. webrtc网页测试

1. 访问网页

在确保开发板上正常运行demo_video_webrtc后，使用电脑浏览器打开源码仓库中的`demo_video_webrtc.html`文件。

**开发板与电脑网页可不在同一个局域网中。**

2. 输入ID

在访问时，可能会弹出界面让你填写ID号，ID号目前demo中使用WLAN网卡MAC地址最后一个字节对应十进制。

例如通过ifconfig查询到WLAN网卡MAC为：

```
wlan0     Link encap:Ethernet  HWaddr 60:C2:2A:0B:B1:85
```

最后一个字节即是`85`，对应的十进制数值为`133`，所以该设备ID号即是`133`。

或者查看开发板上运行成功后的打印，会提示如下：

```
open open ./demo_video_webrtc.html, use deviceId:133
```

将`deviceId:133`中的`133`填写到网页弹窗中即可。

3. 点击播放

以上步骤没问题的话，图中的播放按钮就会显现出来，点击后，等待片刻即可在网页上浏览摄像头实时画面，同时可以观察Linux控制台输出的log，查看是否有异常。

![alt text](figures/ready.png)

## 4. AI大模型

AI模型使用的豆包大模型，如果有使用需求，可以在豆包官网进行购买对应的KEY。

将KEY等信息填写到demo_video_webrtc源码目录下的ailm.config中，才可以继续体验AI大模型的功能。

路径如下：

```
tina5.0/openwrt/package/allwinner/multimedia/rt_media-mpp_demo/src/demo_video_webrtc
├── ailm.config  //AI大模型KEY配置文件
├── aw_log.h
├── aw_log_level.h
├── demo_video_webrtc.c
├── demo_video_webrtc.html
├── fast_ipc.c
├── fast_ipc.h
├── figures
├── low_power.c
├── Makefile
├── README.md
├── rtc_init.sh
├── wifi.c
└── wifi.h
```

### 4.1 AI大模型-文本体验

在确保可以成功看到摄像头实时画面后，在输入框输入问题（不勾选`拍摄`的复选框），点击确认后，稍等片刻就会在下面的显示框流式地显示出来。

![alt text](figures/Text_model.png)

### 4.2 AI大模型-图像体验

在确保可以成功看到摄像头实时画面后，在输入框输入问题（勾选`拍摄`的复选框），点击确认后，稍等片刻就会在下面的显示框流式地显示出来。

勾选拍摄后，开发板会获取点击确定时刻的摄像头画面，将该图片送到云端进行大模型交互。所以此时可以提问一些与当前摄像头画面相关的问题进行体验。

![alt text](figures/Image_model.png)

# 三、FAQ

1. 为什么退出网页后，开发板会进入“死机”?

这是因为demo中检测到退出后，会进入ultra standby休眠，搭配小核的LOW_POWER_APP可以实现低功耗IPC应用。

2. MQTT一直连接不上

可能因为代码中的MQTT服务器饱和与限制，可以自行替换能使用的MQTT服务器。

修改如下代码：

```
ServiceConfiguration service_config = {
	.mqtt_url = "rtpeer.allwinnertech.com",
	.mqtt_port = 8883,
	.client_id = tmp_client_id,
	.http_url = "",
	.http_port = 443,
	.username = mac_addr,
	.password = "Aa123456",
	.pc = NULL
};
```

3. ice服务无法使用

可能因为ice服务器饱和与限制，可以自行替换能使用的ice服务器，或者自行搜索进行搭建。

修改如下代码：

```
PeerConfiguration config = {
	.ice_servers = {
		{
			.urls = "stun:rtpeer.allwinnertech.com:3478",
		},
	},
	.datachannel = DATA_CHANNEL_STRING,
	.video_codec = CODEC_H264,
	.audio_codec = CODEC_PCMA
};
```
