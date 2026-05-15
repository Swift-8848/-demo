# ICM42688P SPI1 + 按键录像工程会话总结

日期：2026-05-14  
项目路径：`/home/v821/v821/tina-v821-v1.3`

## 硬件背景

- SoC：全志 `V821L2-WBX`
- 开发板：百问网 `AvaotaF1` 核心板
- 外接传感器：`ICM42688P`
- 通讯方式：`SPI1`
- ICM42688P 设备节点：`/dev/spidev1.0`
- 视频录制参考 Allwinner MPP sample：`sample_vi2venc2muxer`
- 输出存储目录：`/mnt/extsd`

## 关键决策

1. SPI1 引脚使用 V821 本地参考板一致的 `PD1/PD2/PD3/PD4`。
   - `PD1`: SPI1_CS0
   - `PD2`: SPI1_CLK
   - `PD3`: SPI1_MOSI，接 ICM42688P `SDI`
   - `PD4`: SPI1_MISO，接 ICM42688P `SDO`

2. 不再使用原先的 `PD12/PD13/PD14 + PD8` 配置。
   - 原配置疑似和 I2S/UART/其它复用冲突。
   - `PD8` 在当前设备树中也出现在 `uart1_pins_default` 相关配置里，不适合作为 SPI1 CS 调试首选。

3. 当前内核 `linux-5.4-ansc` 没有可直接用于 ICM42688P 的正式 IIO 驱动。
   - 当前采用 `spidev` 用户态访问和验证。

4. ICM42688P 数据采集采用用户态 FIFO 批量读取。
   - 不使用中断，主循环轮询 FIFO count。
   - 默认 FIFO 累积至少 `4` 包后读取。
   - 单次最多读取 `128` 个 FIFO 包。
   - 输出文件只保存 6 轴 raw 数据。

5. 工程组织已合并。
   - 删除旧的 `openwrt/package/my_apps/helloworld`。
   - `openwrt/package/my_apps` 下现在只保留一个包：`imu_record`。
   - 主流程写在 `main.c`。
   - 传感器采集封装在 `icm42688p_fifo.c/.h`。

6. 录像集成采用“外部进程编排”方式。
   - `imu_record` 不直接静态合入庞大的 MPP sample 代码。
   - 按键触发后 fork/exec 调用：

```sh
sample_vi2venc2muxer -path <tmp_conf>
```

   - 程序会复制并临时改写 MPP 配置里的 `video_dst_file`，原配置文件不被修改。

7. 录像状态输出直接控制 `PL6`。
   - 不使用 `/sys/class/leds`。
   - 开始录像：`PL6 = 高电平`
   - 停止录像：`PL6 = 低电平`
   - 用户态代码优先通过 GPIO chardev 控制，默认自动查找 RTC GPIO chip，line offset 为 `6`。

## 已修改文件

### 设备树

文件：

`device/config/chips/v821/configs/avaota_f1/linux-5.4-ansc/board.dts`

关键改动：

- 添加/修改 SPI1 pinctrl：
  - `spi1_pins_default`: `PD2`, `PD3`, `PD4`
  - `spi1_pins_cs0`: `PD1`
  - `spi1_pins_sleep`: `PD1`, `PD2`, `PD3`, `PD4`

- 启用 `&spi1`：
  - `spi_slave_mode = <0>;`
  - `spi_dbi_enable = <0>;`
  - `spi1_cs_number = <1>;`
  - `sunxi,spi-bus-mode = <SUNXI_SPI_BUS_MASTER>;`
  - `sunxi,spi-cs-mode = <SUNXI_SPI_CS_AUTO>;`
  - `status = "okay";`

- 添加 `icm42688p@0` 子节点：
  - `compatible = "invensense,icm42688p", "rohm,dh2228fv";`
  - `reg = <0x0>;`
  - `spi-max-frequency = <1000000>;`
  - `status = "okay";`

- 当前仓库里的按键节点：

```dts
gpio-keys {
    compatible = "gpio-keys";
    pinctrl-names = "default";
    pinctrl-0 = <&s_key_pins>;
    status = "okay";

    record_button {
        label = "record_button";
        gpios = <&rtc_pio 0 7 1>;
        linux,code = <167>;
        debounce-interval = <50>;
        wakeup-source;
    };
};

s_key_pins: s_key_pins@0 {
    pins = "PL7";
    function = "gpio_in";
    bias-pull-up;
};
```

含义：

- 录像按键：`PL7`
- 输入码：`KEY_RECORD = 167`
- 期望板端出现 `gpio-keys` / `record_button` 对应的 `/dev/input/eventX`

注意：用户当前板端 `cat /proc/bus/input/devices` 只看到 `sunxi-gpadc0/channel0` 和 `channel1`，未看到 `gpio-keys/record_button`。说明当前板端镜像或 DTB 还不是包含此按键节点的版本。

### 用户态工程

当前唯一工程目录：

`openwrt/package/my_apps/imu_record`

文件结构：

```text
openwrt/package/my_apps/imu_record/Makefile
openwrt/package/my_apps/imu_record/README.md
openwrt/package/my_apps/imu_record/files/vi2venc2muxer.conf
openwrt/package/my_apps/imu_record/src/Makefile
openwrt/package/my_apps/imu_record/src/main.c
openwrt/package/my_apps/imu_record/src/icm42688p_fifo.c
openwrt/package/my_apps/imu_record/src/icm42688p_fifo.h
```

主流程：

- `main.c`
  - 解析命令行参数。
  - 等待 Linux input 按键事件。
  - 第一次按键：启动录像、PL6 置高、启动 IMU FIFO 采集线程。
  - 第二次按键：停止录像、停止 IMU、`fsync()` IMU 文件、PL6 置低。
  - 监控录像进程异常退出，如录像进程退出则同步停止 IMU 并拉低 PL6。

传感器模块：

- `icm42688p_fifo.h`
  - 对外接口：

```c
int icm42688p_start(const icm42688p_config_t *cfg, icm42688p_recorder_t **rec);
int icm42688p_stop(icm42688p_recorder_t *rec, icm42688p_stats_t *stats);
```

- `icm42688p_fifo.c`
  - 打开 `/dev/spidev1.0`
  - 配置 SPI mode、bits、speed
  - 配置 ICM42688P
  - FIFO 批量读取
  - 写入 IMU 二进制文件
  - stop 时 `fsync()` 并关闭文件

OpenWrt 包：

- `openwrt/package/my_apps/imu_record/Makefile`
  - 构建并安装 `/usr/bin/imu_record`
  - 安装默认配置 `/etc/imu_record/vi2venc2muxer.conf`
  - 如果 SDK 中存在：

```text
$(LICHEE_PLATFORM_DIR)/allwinner/eyesee-mpp/middleware/sun300iw1/sample/bin/sample_vi2venc2muxer
```

  会安装为：

```sh
/usr/bin/sample_vi2venc2muxer
```

defconfig 已同步：

- `openwrt/target/v821/v821-avaota_f1/defconfig`
  - `CONFIG_PACKAGE_helloworld=y` 已改为 `CONFIG_PACKAGE_imu_record=y`
- `openwrt/target/v821/v821-perf2/defconfig`
  - `CONFIG_PACKAGE_helloworld=y` 已改为 `CONFIG_PACKAGE_imu_record=y`

## ICM42688P 配置

当前传感器配置：

- `PWR_MGMT0 = 0x0F`
  - 加速度计和陀螺仪低噪声模式
- `GYRO_CONFIG0 = 0x07`
  - 陀螺仪 `±2000 dps`
  - 输出速率 `200 Hz`
- `ACCEL_CONFIG0 = 0x47`
  - 加速度计 `±4g`
  - 输出速率 `200 Hz`
- `TMST_CONFIG = 0x23`
- `INTF_CONFIG0 = 0x30`
- `FIFO_CONFIG1 = 0x07`
  - FIFO 包含 accel、gyro、temperature
- `FIFO_CONFIG = 0x40`
  - FIFO stream mode

FIFO 每包按 16 字节 packet 处理：

- header
- accel XYZ
- gyro XYZ
- temperature
- timestamp

最终 IMU 文件只保存：

- accel X/Y/Z
- gyro X/Y/Z

不保存 FIFO temperature 和 FIFO timestamp。

## 输出文件格式

每次录像生成一组同名时间戳文件：

```text
/mnt/extsd/YYYYMMDD_HHMMSS.mp4
/mnt/extsd/YYYYMMDD_HHMMSS.imu.bin
```

如果板端未校时，会出现类似：

```text
/mnt/extsd/19700101_000039.mp4
/mnt/extsd/19700101_000039.imu.bin
```

IMU 二进制格式：

```text
offset  size  desc
0       8     uint64_t start_time_ms, big endian
8       ...   repeated frames

frame:
  int16_be accel_x
  int16_be accel_y
  int16_be accel_z
  int16_be gyro_x
  int16_be gyro_y
  int16_be gyro_z
```

每帧 `12` 字节。文件大小应满足：

```text
file_size = 8 + frames * 12
```

200 Hz 时数据量约：

```text
200 * 12 = 2400 bytes/s
约 8.64 MB/hour
约 207 MB/day
```

## 运行方式

构建进固件后，板端运行：

```sh
imu_record -path /etc/imu_record/vi2venc2muxer.conf
```

如果暂时没有把 `sample_vi2venc2muxer` 安装进 `/usr/bin`，但 SD 卡里已有：

```sh
/mnt/extsd/sample_vi2venc2muxer
/mnt/extsd/vi2venc2muxer.conf
```

可运行：

```sh
imu_record \
  -path /mnt/extsd/vi2venc2muxer.conf \
  -recorder /mnt/extsd/sample_vi2venc2muxer
```

常用参数：

```text
-path conf       MPP vi2venc2muxer 配置文件
-recorder path   sample_vi2venc2muxer 可执行文件路径
-key dev         Linux input event 设备，默认 /dev/input/event0
-key-code code   Linux input key code，默认 KEY_RECORD(167)
-out-dir dir     输出目录，默认 /mnt/extsd
-spi dev         ICM42688P SPI 设备，默认 /dev/spidev1.0
-gpiochip dev    PL6 所在 GPIO chip，默认自动查找 rtc gpiochip
-gpio-line n     GPIO line offset，默认 6，即 PL6
-v               打印 IMU SPI TX/RX
```

如果按键对应 `event1`：

```sh
imu_record \
  -path /mnt/extsd/vi2venc2muxer.conf \
  -recorder /mnt/extsd/sample_vi2venc2muxer \
  -key /dev/input/event1
```

如果自动查找 RTC GPIO chip 失败，先在板端查看：

```sh
ls /dev/gpiochip*
for c in /sys/class/gpio/gpiochip*; do echo $c $(cat $c/label); done
```

然后手动指定：

```sh
imu_record \
  -path /mnt/extsd/vi2venc2muxer.conf \
  -recorder /mnt/extsd/sample_vi2venc2muxer \
  -gpiochip /dev/gpiochipX \
  -gpio-line 6
```

## 板端验证结果

基础 SPI 验证：

```sh
ls /dev/spidev1.0
dmesg | grep -i spi
```

结果：

- `/dev/spidev1.0` 已存在。
- SPI1 控制器 `44026000.spi` probe success。
- `WHO_AM_I = 0x47` 正确。

早期独立 IMU 采集验证：

```text
helloworld -o /tmp/icm42688p_fifo.bin -b 4 -M 128
Stopped. frames=4752 spi_errors=0 dropped_fifo_packets=0
/tmp/icm42688p_fifo.bin = 57032 bytes
8 + 4752 * 12 = 57032
```

默认 `/mnt/extsd` 时间命名版本验证：

```text
helloworld
Writing FIFO data to /mnt/extsd/19700101_000039.bin
Stopped. frames=3477 spi_errors=0 dropped_fifo_packets=0
```

最近一次板端状态：

```text
helloworld
Writing FIFO data to /mnt/extsd/19700101_000042.bin
Stopped. frames=2446 spi_errors=0 dropped_fifo_packets=0
```

结论：

- ICM42688P FIFO 采集链路正常。
- `spi_errors=0`。
- `dropped_fifo_packets=0`。
- 文件名为 `19700101_...` 是板端未校时导致。

当前板端还未验证 `imu_record`，因为用户执行时出现：

```text
imu_record: not found
```

说明新工程还未编译进固件或未手动复制到板端。

当前板端输入设备：

```text
/dev/input/event0 -> sunxi-gpadc0/channel0/input0
/dev/input/event1 -> sunxi-gpadc0/channel1/input0
```

未看到 `gpio-keys/record_button`，说明当前板端 DTB 还未包含 PL7 按键节点，或该节点未生效。

## 本地验证

新工程本地编译检查通过：

```sh
gcc -Wall -Wextra -Werror -std=c99 -pthread \
  openwrt/package/my_apps/imu_record/src/main.c \
  openwrt/package/my_apps/imu_record/src/icm42688p_fifo.c \
  -o /tmp/imu_record_werror
```

工程内 Makefile 编译检查通过：

```sh
make -C openwrt/package/my_apps/imu_record/src clean imu_record
make -C openwrt/package/my_apps/imu_record/src clean
```

## 当前结论

- SPI1 通讯已经打通。
- ICM42688P 已能稳定 FIFO 批量采集并保存 6 轴 raw 数据。
- 用户态传感器代码已封装成外部调用模块。
- `my_apps` 下两个旧工程已合并为一个 `imu_record` 工程。
- `imu_record` 负责按键触发、视频录制进程、IMU 采集线程、PL6 状态输出。
- 需要重新构建/部署固件后，板端才会有 `/usr/bin/imu_record`。

## 注意事项

1. 板端系统时间需要校准。
   - 当前默认文件名依赖系统时间。
   - 如果不校时，文件名和文件头里的绝对时间戳会是 `1970-01-01` 附近。

```sh
date
date -s "2026-05-14 12:30:00"
```

2. `/mnt/extsd` 必须已挂载并可写。
   - 录像和 IMU 文件都会写到该目录。

3. 长时间运行时注意存储空间。
   - IMU 数据约 `8.64 MB/hour`。
   - 视频文件大小由 MPP 配置中的 bitrate、分辨率和录制时长决定。

4. 当前 IMU 文件只在 stop 时 `fsync()`。
   - 正常停止录像会同步 IMU 文件。
   - 直接断电仍可能丢失最后一小段数据。

5. `PL6` 当前由用户态 GPIO chardev 直接控制。
   - 需要确保 PL6 没有被其它驱动占用。
   - 如果 GPIO line request 失败，检查 `rtc_pio` gpiochip 和 PL6 复用状态。

6. 按键输入当前依赖 `/dev/input/eventX`。
   - 仓库设备树期望 PL7 `gpio-keys` 产生 `KEY_RECORD=167`。
   - 当前板端未看到该 input 设备，需要更新 DTB/固件后再验证。

## 待办事项

1. 重新构建并部署包含 `imu_record` 的固件。
   - 确认板端存在：

```sh
/usr/bin/imu_record
/etc/imu_record/vi2venc2muxer.conf
/usr/bin/sample_vi2venc2muxer
```

2. 验证 PL7 按键节点是否生效。

```sh
cat /proc/bus/input/devices
```

期望看到 `gpio-keys` 或 `record_button`，并找到对应 `eventX`。

3. 验证 PL6 控制。
   - 开始录像时 PL6 应为高电平。
   - 停止录像时 PL6 应为低电平。

4. 板端完整联调。
   - 按键一次开始录像，生成 `.mp4` 和 `.imu.bin`。
   - 再按一次停止录像，确认 IMU 统计：

```text
imu_frames > 0
spi_errors = 0
dropped = 0
```

5. 长期运行可靠性增强。
   - IMU 周期性 `fsync()`。
   - 磁盘剩余空间检查。
   - 按时间或大小自动分片。

6. 可选的数据校验工具。
   - PC 端或板端脚本解析 `.imu.bin`：
     - 读取前 8 字节 `start_time_ms`
     - 按 12 字节解析每帧 6 轴
     - 校验 `(size - 8) % 12 == 0`

## 参考信息

- ICM42688P `WHO_AM_I` 寄存器：`0x75`
- ICM42688P `WHO_AM_I` 期望值：`0x47`
- FIFO packet 当前按 16 字节 packet 3 处理。
- ICM42688P 数据手册参考：
  - https://www.digikey.com/en/htmldatasheets/production/5637231/0/0/1/icm-42688-p.html
- Allwinner V821 MPP sample 文档：
  - https://docs.aw-ol.com/docs/soc/v821/mpp/mpp_sample_video#视频输入编码和封装-mp4
