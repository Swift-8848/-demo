# imu_record

`imu_record` is a small orchestrator around Allwinner `sample_vi2venc2muxer`.
It waits for a GPIO key event. One press starts MP4 recording and ICM42688P FIFO
logging. The next press stops the video process, stops IMU logging, and calls
`fsync()` in the IMU module. By default the trigger key is on PL7: pull-up when
released, grounded when pressed.

## Installed Files

- `/usr/bin/imu_record`

`sample_vi2venc2muxer` and `vi2venc2muxer.conf` are expected on the TF card
mounted at `/mnt/extsd`.

## Default Runtime Behavior

```sh
imu_record
```

Defaults:

- Key GPIO chip: `/dev/gpiochip1`
- Key GPIO line: `7` (`PL7`, active low, falling-edge trigger)
- Record indicator GPIO: `/dev/gpiochip1` line `6` (`PL6`, high while recording)
- Output directory: `/mnt/extsd`
- Recorder binary: `/mnt/extsd/sample_vi2venc2muxer`
- Recorder config: `/mnt/extsd/vi2venc2muxer.conf`
- SPI device: `/dev/spidev1.0`

Each recording creates matching files with the same timestamp stem:

```text
/mnt/extsd/YYYYMMDD_HHMMSS.mp4
/mnt/extsd/YYYYMMDD_HHMMSS.imu.bin
```

The program rewrites `video_dst_file` from the given `-path` config into a
temporary config under `/tmp`, so the original config file is not modified.

## Board-Specific Options

Use these when the PL7 GPIO chip differs:

```sh
imu_record \
  -key-gpiochip /dev/gpiochip1 \
  -key-gpio-line 7
```

Use these when the record indicator pin differs:

```sh
imu_record \
  -gpiochip /dev/gpiochip1 \
  -gpio-line 6
```

Set `-recorder /path/to/sample_vi2venc2muxer` if the recorder binary is not at
`/mnt/extsd/sample_vi2venc2muxer`.

Use `-key /dev/input/eventX -key-code 167` only when the key is exported as a
Linux input event.

## IMU Binary Format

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

At 200 Hz the IMU file grows by about `8.64 MB/hour`.
