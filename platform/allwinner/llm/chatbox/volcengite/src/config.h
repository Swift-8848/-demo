#ifndef __DEMO_CONFIG_H__
#define __DEMO_CONFIG_H__

#define MOUNT_PATH "/mnt/extsd/"

#ifdef CHATBOX_VOLCENGITE_VISION
#define ENABLE_VIDEO 1 //VisionConfig
#endif

#ifdef CHATBOX_VOLCENGITE_LOCAL_PREVIEW
#define ENABLE_LOCAL_PREVIEW 1
#endif

#define AUDIO_USE_STDOPUS 1
#define ENABLE_AUDIO_AEC 1
#define ENABLE_AUDIO_ANS 1

// #define ENABLE_VIDEO_DUMP 1

#define ISP_RUN 1
#define SENSOR_WIDTH 1280
#define SENSOR_HEIGHT 720

#define JPEG_WIDTH (480)
#define JPEG_HEIGHT (854)

#endif  //__DEMO_CONFIG_H__