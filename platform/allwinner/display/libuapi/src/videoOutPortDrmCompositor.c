/** @file
  @brief DrmCompositor for video layers.
  @author eric_wang(AWA0099), PDC-PD5
  @date 2025/05/22
  Copyright (C), 2020-2030, Allwinner Tech. Co., Ltd.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/prctl.h>
#include <asm/types.h>
//#include <linux/fb.h>
//#include <linux/videodev2.h>
#include <inttypes.h>

#include <ion_mem_alloc.h>

#include <videoOutPort.h>
//#include "yuv_rotate.h"
#include "disp_DrmCompositor.h"
#include "libuapi_log.h"
#include "libuapi_message_queue.h"
#include <base_list.h>

#define DIV_ROUND_UP(n, d) (((n) + (d) - 1) / (d))

#  define DRM_CARD          "/dev/dri/card0"
#  define DRM_CONNECTOR_ID  -1000000ll/*  -1 for the first connected one */

#define DRM_FOURCC DRM_FORMAT_NV21

/**
  temporary definition. It is better to use kernel user header file.
  ref to [bsp/drivers/drm/sunxi_device/hardware/lowlevel_de/de_base.h]
*/
enum de_eotf {
    DE_EOTF_RESERVED = 0x000,
    DE_EOTF_BT709 = 0x001,
    DE_EOTF_UNDEF = 0x002,
    DE_EOTF_GAMMA22 = 0x004, /* SDR */
    DE_EOTF_GAMMA28 = 0x005,
    DE_EOTF_BT601 = 0x006,
    DE_EOTF_SMPTE240M = 0x007,
    DE_EOTF_LINEAR = 0x008,
    DE_EOTF_LOG100 = 0x009,
    DE_EOTF_LOG100S10 = 0x00a,
    DE_EOTF_IEC61966_2_4 = 0x00b,
    DE_EOTF_BT1361 = 0x00c,
    DE_EOTF_IEC61966_2_1 = 0X00d,
    DE_EOTF_BT2020_0 = 0x00e,
    DE_EOTF_BT2020_1 = 0x00f,
    DE_EOTF_SMPTE2084 = 0x010, /* HDR10 */
    DE_EOTF_SMPTE428_1 = 0x011,
    DE_EOTF_ARIB_STD_B67 = 0x012, /* HLG */
};

enum de_color_space {
    DE_COLOR_SPACE_GBR = 0,
    DE_COLOR_SPACE_BT709 = 1,
    DE_COLOR_SPACE_FCC = 2,
    DE_COLOR_SPACE_BT470BG = 3,
    DE_COLOR_SPACE_BT601 = 4,
    DE_COLOR_SPACE_SMPTE240M = 5,
    DE_COLOR_SPACE_YCGCO = 6,
    DE_COLOR_SPACE_BT2020NC = 7,
    DE_COLOR_SPACE_BT2020C = 8,
};

enum de_color_range {
    DE_COLOR_RANGE_DEFAULT = 0, /*default*/
    DE_COLOR_RANGE_0_255  = 1, /*full*/
    DE_COLOR_RANGE_16_235 = 2, /*limited*/
};

static struct drm_dev drm_dev =
{
    .fd = -1,
    .nRefCnt = 0,
    .stDevLock = PTHREAD_MUTEX_INITIALIZER,
};

static unsigned int mLayerStatus[CHN_NUM][LYL_NUM];

static bool bVsyncFlag = false;

static int64_t GetNowUs()
{
//    struct timeval tv;
//    gettimeofday(&tv, NULL);
//    return (long long) tv.tv_sec * 1000000ll + tv.tv_usec;

    int64_t curr;
    struct timespec t;
    t.tv_sec = t.tv_nsec = 0;
    clock_gettime(CLOCK_MONOTONIC, &t);
    curr = ((int64_t)(t.tv_sec)*1000000000LL + t.tv_nsec)/1000LL;
    return curr;
}

static int getPlaneNumOfVideoPixelFormat(VideoPixelFormat eFormat)
{
    int nPlaneNum = 0;
    switch(eFormat)
    {
    case VIDEO_PIXEL_FORMAT_YUV_PLANER_420:
    case VIDEO_PIXEL_FORMAT_YV12:
    {
        nPlaneNum = 3;
        break;
    }
    case VIDEO_PIXEL_FORMAT_NV21:
    case VIDEO_PIXEL_FORMAT_NV12:
    {
        nPlaneNum = 2;
        break;
    }
    case VIDEO_PIXEL_FORMAT_RGBA:
    case VIDEO_PIXEL_FORMAT_ARGB:
    case VIDEO_PIXEL_FORMAT_ABGR:
    case VIDEO_PIXEL_FORMAT_BGRA:
    {
        nPlaneNum = 1;
        break;
    }
    default:
    {
        aw_loge("fatal error! not support pixel format:%d", eFormat);
        nPlaneNum = 2;
        break;
    }
    }
    return nPlaneNum;
}

/**
  @return
    DRM_FORMAT_NV21
*/
static uint32_t convertVideoPixelFormat2DrmFormat(VideoPixelFormat eFormat)
{
    uint32_t eDrmFormat;
    switch(eFormat)
    {
    case VIDEO_PIXEL_FORMAT_YUV_PLANER_420:
    {
        eDrmFormat = DRM_FORMAT_YUV420;
        break;
    }
    case VIDEO_PIXEL_FORMAT_YV12:
    {
        eDrmFormat = DRM_FORMAT_YVU420;
        break;
    }
    case VIDEO_PIXEL_FORMAT_NV21:
    {
        eDrmFormat = DRM_FORMAT_NV21;
        break;
    }
    case VIDEO_PIXEL_FORMAT_NV12:
    {
        eDrmFormat = DRM_FORMAT_NV12;
        break;
    }
    case VIDEO_PIXEL_FORMAT_RGBA:
    {
        eDrmFormat = DRM_FORMAT_RGBA8888;
        break;
    }
    case VIDEO_PIXEL_FORMAT_ARGB:
    {
        eDrmFormat = DRM_FORMAT_ARGB8888;
        break;
    }
    case VIDEO_PIXEL_FORMAT_ABGR:
    {
        eDrmFormat = DRM_FORMAT_ABGR8888;
        break;
    }
    case VIDEO_PIXEL_FORMAT_BGRA:
    {
        eDrmFormat = DRM_FORMAT_BGRA8888;
        break;
    }
    default:
    {
        aw_loge("fatal error! not support pixel format:%d", eFormat);
        eDrmFormat = DRM_FORMAT_NV12;
        break;
    }
    }
    return eDrmFormat;
}

static enum de_color_space convertVcolor_space2de_color_space(Vcolor_space eSrc)
{
    enum de_color_space eDst;
    switch (eSrc)
    {
    case VIDEO_BT601:
    {
        eDst = DE_COLOR_SPACE_BT601;
        break;
    }
    case VIDEO_BT709:
    {
        eDst = DE_COLOR_SPACE_BT709;
        break;
    }
    case VIDEO_YCC:
    {
        eDst = DE_COLOR_SPACE_BT601;
        break;
    }
    default:
    {
        aw_loge("fatal error! unknown libuapi color space:%d", eSrc);
        eDst = DE_COLOR_SPACE_BT709;
        break;
    }
    }
    return eDst;
}

static enum de_color_range convertVColorRangeE2de_color_range(VColorRangeE eSrc)
{
    enum de_color_range eDst;
    switch (eSrc)
    {
    case VColorRange_UNSPECIFIED:
    {
        eDst = DE_COLOR_RANGE_DEFAULT;
        break;
    }
    case VColorRange_FULL:
    {
        eDst = DE_COLOR_RANGE_0_255;
        break;
    }
    case VColorRange_LIMITED:
    {
        eDst = DE_COLOR_RANGE_16_235;
        break;
    }
    default:
    {
        eDst = DE_COLOR_RANGE_0_255;
        break;
    }
    }
    return eDst;
}

static enum de_eotf convertVColorTransferE2de_eotf(VColorTransferE eSrc)
{
    enum de_eotf eDst;
    switch (eSrc)
    {
    case VColorTransfer_UNSPECIFIED:
    {
        eDst = DE_EOTF_UNDEF;
        break;
    }
    case VColorTransfer_LINEAR:
    {
        eDst = DE_EOTF_LINEAR;
        break;
    }
    case VColorTransfer_SRGB:
    {
        eDst = DE_EOTF_IEC61966_2_1;
        break;
    }
    case VColorTransfer_SMPTE_170M:
    {
        eDst = DE_EOTF_BT601;
        break;
    }
    case VColorTransfer_GAMMA2_2:
    {
        eDst = DE_EOTF_GAMMA22;
        break;
    }
    case VColorTransfer_GAMMA2_8:
    {
        eDst = DE_EOTF_GAMMA28;
        break;
    }
    case VColorTransfer_ST2084:
    {
        eDst = DE_EOTF_SMPTE2084;
        break;
    }
    case VColorTransfer_HLG:
    {
        eDst = DE_EOTF_ARIB_STD_B67;
        break;
    }
    default:
    {
        eDst = DE_EOTF_UNDEF;
        break;
    }
    }
    return eDst;
}

/**
  @return
    0:success
    -1:fail
*/
static int generatePropName(char *pPropName, int nPropNameSize, char *pPropStemName, int nLocalLyl)
{
    int nNeedBytes;
    if (0 == nLocalLyl)
    {
        nNeedBytes = snprintf(pPropName, nPropNameSize, "%s", pPropStemName);
    }
    else
    {
        nNeedBytes = snprintf(pPropName, nPropNameSize, "%s%d", pPropStemName, nLocalLyl);
    }
    if (nNeedBytes >= nPropNameSize)
    {
        aw_loge("fatal error! PropNameSize is not enough![%d >= %d]", nNeedBytes, nPropNameSize);
        return -1;
    }
    else
    {
        return 0;
    }
}

DrmFrameInfo *CreateDrmFrameInfo()
{
    DrmFrameInfo *pNode = (DrmFrameInfo *)calloc(1, sizeof(DrmFrameInfo));
    if(NULL == pNode)
    {
        aw_loge("fatal error! malloc fail[%s]!", strerror(errno));
        return NULL;
    }
    pNode->primeHandle = -1;
    pNode->fbHandle = -1;
    return pNode;
}

void DeleteDrmFrameInfo(DrmFrameInfo *pThiz)
{
    free(pThiz);
}

static uint32_t get_plane_property_id(DrmVideoLayerInfo *pLayer, const char *name)
{
    uint32_t i;

    aw_logv("Find plane property: %s\n", name);

    for (i = 0; i < pLayer->count_plane_props; ++i)
        if (!strcmp(pLayer->plane_props[i]->name, name))
            return pLayer->plane_props[i]->prop_id;

    aw_loge("fatal error! Unknown plane property: %s\n", name);

    return 0;
}

static uint32_t get_crtc_property_id(const char *name)
{
    uint32_t i;

    aw_logd("Find crtc property: %s\n", name);

    for (i = 0; i < drm_dev.count_crtc_props; ++i)
        if (!strcmp(drm_dev.crtc_props[i]->name, name))
            return drm_dev.crtc_props[i]->prop_id;

    aw_loge("fatal error! Unknown crtc property: %s\n", name);

    return 0;
}

static uint32_t get_conn_property_id(const char *name)
{
    uint32_t i;

    aw_logd("Find conn property: %s\n", name);

    for (i = 0; i < drm_dev.count_conn_props; ++i)
        if (!strcmp(drm_dev.conn_props[i]->name, name))
            return drm_dev.conn_props[i]->prop_id;

    aw_loge("fatal error! Unknown conn property: %s\n", name);

    return 0;
}

static int drm_get_plane_props(DrmVideoLayerInfo *pLayer)
{
    drmModeObjectPropertiesPtr props = drmModeObjectGetProperties(drm_dev.fd, pLayer->plane_id, DRM_MODE_OBJECT_PLANE);
    if (!props)
    {
        aw_loge("fatal error! drmModeObjectGetProperties failed");
    }
    aw_logd("Found %u plane[%d]_id[%d] props", props->count_props, pLayer->nPlaneIdx, pLayer->plane_id);
    if (props->count_props > 128)
    {
        aw_loge("fatal error! plane[%d]_id[%d] Found %u plane props, too many!", pLayer->nPlaneIdx, pLayer->plane_id,
            props->count_props);
    }
    pLayer->count_plane_props = props->count_props;
    uint32_t i;
    for (i = 0; i < props->count_props; i++)
    {
        pLayer->plane_props[i] = drmModeGetProperty(drm_dev.fd, props->props[i]);
        aw_logd("Added plane[%d]_id[%d] prop %u:%s\n", pLayer->nPlaneIdx, pLayer->plane_id, pLayer->plane_props[i]->prop_id,
            pLayer->plane_props[i]->name);
    }
    drmModeFreeObjectProperties(props);

    return 0;
}

static int drm_get_crtc_props(void)
{
    uint32_t i;

    drmModeObjectPropertiesPtr props = drmModeObjectGetProperties(drm_dev.fd, drm_dev.crtc_id, DRM_MODE_OBJECT_CRTC);
    if (!props)
    {
        aw_logw("drmModeObjectGetProperties failed\n");
        return -1;
    }
    aw_logd("Found %u crtc props\n", props->count_props);
    if (props->count_props > 128)
    {
        aw_loge("fatal error! crtc_id[%d] Found %u crtc props, too many!", drm_dev.crtc_id, props->count_props);
    }
    drm_dev.count_crtc_props = props->count_props;
    for (i = 0; i < props->count_props; i++)
    {
        drm_dev.crtc_props[i] = drmModeGetProperty(drm_dev.fd, props->props[i]);
        aw_logd("Added crtc prop %u:%s\n", drm_dev.crtc_props[i]->prop_id, drm_dev.crtc_props[i]->name);
    }
    drmModeFreeObjectProperties(props);

    return 0;
}

static int drm_get_conn_props(void)
{
    uint32_t i;

    drmModeObjectPropertiesPtr props = drmModeObjectGetProperties(drm_dev.fd, drm_dev.conn_id, DRM_MODE_OBJECT_CONNECTOR);
    if (!props)
    {
        aw_logw("drmModeObjectGetProperties failed\n");
        return -1;
    }
    aw_logd("Found %u connector props\n", props->count_props);
    if (props->count_props > 128)
    {
        aw_loge("fatal error! conn_id[%d] Found %u crtc props, too many!", drm_dev.conn_id, props->count_props);
    }
    drm_dev.count_conn_props = props->count_props;
    for (i = 0; i < props->count_props; i++)
    {
        drm_dev.conn_props[i] = drmModeGetProperty(drm_dev.fd, props->props[i]);
        aw_logd("Added connector prop %u:%s\n", drm_dev.conn_props[i]->prop_id, drm_dev.conn_props[i]->name);
    }
    drmModeFreeObjectProperties(props);

    return 0;
}

static int drm_add_plane_property(DrmVideoLayerInfo *pLayer, const char *name, uint64_t value)
{
    int ret;
    uint32_t prop_id = get_plane_property_id(pLayer, name);

    if (!prop_id)
    {
        aw_logw("Couldn't find plane prop %s\n", name);
        return -1;
    }

    ret = drmModeAtomicAddProperty(drm_dev.req, pLayer->plane_id, prop_id, value);
    if (ret < 0)
    {
        aw_logw("drmModeAtomicAddProperty (%s:%" PRIu64 ") failed: %d\n", name, value, ret);
        return ret;
    }

    return 0;
}

static int drm_add_crtc_property(const char *name, uint64_t value)
{
    int ret;
    uint32_t prop_id = get_crtc_property_id(name);

    if (!prop_id)
    {
        aw_logw("Couldn't find crtc prop %s\n", name);
        return -1;
    }

    ret = drmModeAtomicAddProperty(drm_dev.req, drm_dev.crtc_id, get_crtc_property_id(name), value);
    if (ret < 0)
    {
        aw_logw("drmModeAtomicAddProperty (%s:%" PRIu64 ") failed: %d\n", name, value, ret);
        return ret;
    }

    return 0;
}

static int drm_add_conn_property(const char *name, uint64_t value)
{
    int ret;
    uint32_t prop_id = get_conn_property_id(name);

    if (!prop_id)
    {
        aw_logw("Couldn't find conn prop %s\n", name);
        return -1;
    }

    ret = drmModeAtomicAddProperty(drm_dev.req, drm_dev.conn_id, get_conn_property_id(name), value);
    if (ret < 0)
    {
        aw_logw("drmModeAtomicAddProperty (%s:%" PRIu64 ") failed: %d\n", name, value, ret);
        return ret;
    }

    return 0;
}

static int drm_find_connector(void)
{
    drmModeConnector *conn = NULL;
    drmModeEncoder *enc = NULL;
    drmModeRes *res;
    int i;

    if ((res = drmModeGetResources(drm_dev.fd)) == NULL)
    {
        aw_logw("drmModeGetResources() failed");
        return -1;
    }

    if (res->count_crtcs <= 0)
    {
        aw_logw("no Crtcs");
        goto free_res;
    }

    /* find all available connectors */
    for (i = 0; i < res->count_connectors; i++)
    {
        conn = drmModeGetConnector(drm_dev.fd, res->connectors[i]);
        if (!conn)
            continue;

#if DRM_CONNECTOR_ID >= 0
        if (conn->connector_id != DRM_CONNECTOR_ID)
        {
            drmModeFreeConnector(conn);
            continue;
        }
#endif

        if (conn->connection == DRM_MODE_CONNECTED)
        {
            aw_logd("drm: connector %d: connected\n", conn->connector_id);
        }
        else if (conn->connection == DRM_MODE_DISCONNECTED)
        {
            aw_logd("drm: connector %d: disconnected\n", conn->connector_id);
        }
        else if (conn->connection == DRM_MODE_UNKNOWNCONNECTION)
        {
            aw_logd("drm: connector %d: unknownconnection\n", conn->connector_id);
        }
        else
        {
            aw_logd("drm: connector %d: unknown\n", conn->connector_id);
        }

        if (conn->connection == DRM_MODE_CONNECTED && conn->count_modes > 0)
        {
            aw_logd("conn[%d/%d] id:%d, count_modes:%d, connected", i, res->count_connectors, conn->connector_id,
                conn->count_modes);
            switch (conn->connector_type)
            {
            case DRM_MODE_CONNECTOR_LVDS:
                aw_logd("Connected display is an LCD panel.");
                break;
            case DRM_MODE_CONNECTOR_HDMIA:
            case DRM_MODE_CONNECTOR_HDMIB:
                aw_logd("Connected display is HDMI.");
                break;
            default:
                aw_logd("Connected display is %d", conn->connector_type);
                break;
            }
            break;
        }

        drmModeFreeConnector(conn);
        conn = NULL;
    };

    if (!conn)
    {
        aw_logw("suitable connector not found\n");
        goto free_res;
    }

    drm_dev.conn_id = conn->connector_id;
    aw_logd("conn_id: %d\n", drm_dev.conn_id);
    drm_dev.mmWidth = conn->mmWidth;
    drm_dev.mmHeight = conn->mmHeight;

    memcpy(&drm_dev.mode, &conn->modes[0], sizeof(drmModeModeInfo));

    if (drmModeCreatePropertyBlob(drm_dev.fd, &drm_dev.mode, sizeof(drm_dev.mode), &drm_dev.blob_id))
    {
        aw_logw("error creating mode blob\n");
        goto free_res;
    }

    drm_dev.width = conn->modes[0].hdisplay;
    drm_dev.height = conn->modes[0].vdisplay;

    for (i = 0 ; i < res->count_encoders; i++)
    {
        enc = drmModeGetEncoder(drm_dev.fd, res->encoders[i]);
        if (!enc)
            continue;

        aw_logd("enc%d/%d enc_id %d conn enc_id %d\n", i, res->count_encoders, enc->encoder_id, conn->encoder_id);

        if (enc->encoder_id == conn->encoder_id)
            break;

        drmModeFreeEncoder(enc);
        enc = NULL;
    }

    if (enc)
    {
        drm_dev.enc_id = enc->encoder_id;
        aw_logd("enc_id: %d\n", drm_dev.enc_id);
        drm_dev.crtc_id = enc->crtc_id;
        aw_logd("crtc_id: %d\n", drm_dev.crtc_id);
        drmModeFreeEncoder(enc);
    }
    else
    {
        /* Encoder hasn't been associated yet, look it up */
        for (i = 0; i < conn->count_encoders; i++)
        {
            int crtc, crtc_id = -1;

            enc = drmModeGetEncoder(drm_dev.fd, conn->encoders[i]);
            if (!enc)
                continue;

            for (crtc = 0 ; crtc < res->count_crtcs; crtc++)
            {
                uint32_t crtc_mask = 1 << crtc;

                crtc_id = res->crtcs[crtc];

                aw_logd("enc_id %d crtc%d id %d mask %x possible %x", enc->encoder_id, crtc, crtc_id, crtc_mask, enc->possible_crtcs);

                if (enc->possible_crtcs & crtc_mask)
                    break;
            }

            if (crtc_id > 0)
            {
                drm_dev.enc_id = enc->encoder_id;
                aw_logd("enc_id: %d\n", drm_dev.enc_id);
                drm_dev.crtc_id = crtc_id;
                aw_logd("crtc_id: %d\n", drm_dev.crtc_id);
                break;
            }

            drmModeFreeEncoder(enc);
            enc = NULL;
        }

        if (!enc)
        {
            aw_logw("suitable encoder not found\n");
            goto free_res;
        }

        drmModeFreeEncoder(enc);
    }

    if (conn)
    {
        drmModeFreeConnector(conn);
        conn = NULL;
    }

    drm_dev.crtc_idx = -1;

    for (i = 0; i < res->count_crtcs; ++i)
    {
        if (drm_dev.crtc_id == res->crtcs[i])
        {
            drm_dev.crtc_idx = i;
            break;
        }
    }

    if (drm_dev.crtc_idx == -1)
    {
        aw_logw("drm: CRTC not found\n");
        goto free_res;
    }

    aw_logd("crtc_idx: %d\n", drm_dev.crtc_idx);
    drm_dev.pRes = res;

    return 0;

free_res:
    drmModeFreeResources(res);

    return -1;
}

static int drm_open(const char *path)
{
    int fd, flags;
    uint64_t has_dumb;
    int ret;

    fd = open(path, O_RDWR);
    if (fd < 0)
    {
        aw_logw("cannot open \"%s\"\n", path);
        return -1;
    }

    /* set FD_CLOEXEC flag */
    if ((flags = fcntl(fd, F_GETFD)) < 0 || fcntl(fd, F_SETFD, flags | FD_CLOEXEC) < 0)
    {
        aw_logw("fcntl FD_CLOEXEC failed\n");
        goto err;
    }

    /* check capability */
    ret = drmGetCap(fd, DRM_CAP_DUMB_BUFFER, &has_dumb);
    if (ret < 0 || has_dumb == 0)
    {
        aw_logw("drmGetCap DRM_CAP_DUMB_BUFFER failed or \"%s\" doesn't have dumb buffer\n", path);
        goto err;
    }

    return fd;
err:
    close(fd);
    return -1;
}

static void page_flip_handler(int fd, unsigned int sequence, unsigned int tv_sec,
                  unsigned int tv_usec, void *user_data)
{
    aw_logd("flip\n");
}

static void drmEventCb_vblank_handler(int fd, unsigned int sequence,  unsigned int tv_sec, unsigned int tv_usec,
    void *user_data)
{
    //aw_logd("%d-%u-%u-%u-%p", fd, sequence, tv_sec, tv_usec, user_data);
    if (bVsyncFlag)
    {
        aw_loge("fatal error! why vsync flag is true?");
    }
    bVsyncFlag = true;

    drmVBlank vbl;
    memset(&vbl, 0, sizeof(vbl));
    int64_t EndTm; //unit:us
    VBlankStatInfo *info = user_data;
    double t;

    vbl.request.type = DRM_VBLANK_RELATIVE | DRM_VBLANK_EVENT;
    vbl.request.sequence = 1;
    vbl.request.signal = (unsigned long)user_data;

    drmWaitVBlank(fd, &vbl);

    //stat vsync frequency.
    info->nVblCount++;
    if (info->nVblCount == 60)
    {
        EndTm = GetNowUs();
        t = (double)(EndTm - info->StartTm)/1000000;
        aw_logd("VBlank freq: %.02fHz", info->nVblCount / t);

        info->nVblCount = 0;
        info->StartTm = EndTm;
    }
}

static int drm_setup()
{
    int ret;
    const char *device_path = NULL;

    device_path = getenv("DRM_CARD\n");
    if (!device_path)
        device_path = DRM_CARD;

    drm_dev.fd = drm_open(device_path);
    if (drm_dev.fd < 0)
        return -1;

    ret = drmSetClientCap(drm_dev.fd, DRM_CLIENT_CAP_ATOMIC, 1);
    if (ret)
    {
        aw_logw("No atomic modesetting support: %s\n", strerror(errno));
        goto err;
    }

    ret = drm_find_connector();
    if (ret)
    {
        aw_logw("available drm devices not found\n");
        goto err;
    }

    drm_dev.pPlaneRes = drmModeGetPlaneResources(drm_dev.fd);
    if (drm_dev.pPlaneRes != NULL)
    {
        aw_logd("plane count:%d", drm_dev.pPlaneRes->count_planes);
        for (int idx = 0; idx < drm_dev.pPlaneRes->count_planes; idx++)
        {
            aw_logd("plane[%d]_objectId: %d", idx, drm_dev.pPlaneRes->planes[idx]);
        }
    }

//    ret = find_plane(fourcc, &drm_dev.plane_id, drm_dev.crtc_id, drm_dev.crtc_idx);
//    if (ret) {
//        aw_logw("Cannot find plane\n");
//        goto err;
//    }

//    drm_dev.plane = drmModeGetPlane(drm_dev.fd, drm_dev.plane_id);
//    if (!drm_dev.plane) {
//        aw_logw("Cannot get plane\n");
//        goto err;
//    }

    drm_dev.crtc = drmModeGetCrtc(drm_dev.fd, drm_dev.crtc_id);
    if (!drm_dev.crtc)
    {
        aw_logw("Cannot get crtc\n");
        goto err;
    }

    drm_dev.conn = drmModeGetConnector(drm_dev.fd, drm_dev.conn_id);
    if (!drm_dev.conn)
    {
        aw_logw("Cannot get connector\n");
        goto err;
    }

//    ret = drm_get_plane_props();
//    if (ret) {
//        aw_logw("Cannot get plane props\n");
//        goto err;
//    }

    ret = drm_get_crtc_props();
    if (ret)
    {
        aw_logw("Cannot get crtc props\n");
        goto err;
    }

    ret = drm_get_conn_props();
    if (ret)
    {
        aw_logw("Cannot get connector props\n");
        goto err;
    }

    drm_dev.drm_event_ctx.version = DRM_EVENT_CONTEXT_VERSION;
    drm_dev.drm_event_ctx.vblank_handler = drmEventCb_vblank_handler;
    //drm_dev.drm_event_ctx.page_flip_handler = page_flip_handler;

    //drm_dev.fourcc = fourcc;

    drm_dev.bModeSet = false;

    aw_logd("drm: Found connector_id: %d crtc_id: %d", drm_dev.conn_id, drm_dev.crtc_id);

    aw_logd("drm: %dx%d (%dmm X% dmm)", drm_dev.width, drm_dev.height, drm_dev.mmWidth, drm_dev.mmHeight);

    return 0;

err:
    close(drm_dev.fd);
    return -1;
}

#if 0
int drm_allocate_dumb(uint32_t buf_width, uint32_t buf_height, struct drm_buffer *buf)
{
    struct drm_mode_create_dumb creq;
    struct drm_mode_map_dumb mreq;
    uint32_t handles[4] = {0}, pitches[4] = {0}, offsets[4] = {0};
    int ret;

    /* create dumb buffer */
    memset(&creq, 0, sizeof(creq));
    creq.width = buf_width;
    creq.height = buf_height * 3 / 2;
    creq.bpp = 8;
    ret = drmIoctl(drm_dev.fd, DRM_IOCTL_MODE_CREATE_DUMB, &creq);
    if (ret < 0)
    {
        aw_logw("DRM_IOCTL_MODE_CREATE_DUMB fail\n");
        return -1;
    }

    buf->handle = creq.handle;
    buf->pitch = creq.pitch;
    aw_logd("pitch %d\n", buf->pitch);
    buf->size = creq.size;
    aw_logd("size %ld\n", buf->size);

    /* prepare buffer for memory mapping */
    memset(&mreq, 0, sizeof(mreq));
    mreq.handle = creq.handle;
    ret = drmIoctl(drm_dev.fd, DRM_IOCTL_MODE_MAP_DUMB, &mreq);
    if (ret)
    {
        aw_logw("DRM_IOCTL_MODE_MAP_DUMB fail\n");
        return -1;
    }

    buf->offset = mreq.offset;

    /* perform actual memory mapping */
    buf->map = mmap(0, creq.size, PROT_READ | PROT_WRITE, MAP_SHARED, drm_dev.fd, mreq.offset);
    if (buf->map == MAP_FAILED)
    {
        aw_logw("mmap fail\n");
        return -1;
    }

    /* clear the framebuffer to 0 (= full transparency in ARGB8888) */
    memset(buf->map, 0, creq.size);

    /* create framebuffer object for the dumb-buffer */
    handles[0] = creq.handle;
    pitches[0] = creq.pitch;
    offsets[0] = 0;
    pitches[1] = pitches[0];
    offsets[1] = pitches[0] * buf_height;
    handles[1] = creq.handle;
    ret = drmModeAddFB2(drm_dev.fd, buf_width, buf_height, drm_dev.fourcc, handles, pitches, offsets, &buf->fb_handle, 0);
    if (ret)
    {
        aw_logw("drmModeAddFB fail\n");
        return -1;
    }

    return 0;
}

static int drm_free_dumb(struct drm_buffer *buf)
{
    struct drm_mode_destroy_dumb arg;
    int ret;

    munmap(buf->map, buf->size);
    /* Free DUMB buffers */
    memset(&arg, 0, sizeof(arg));
    arg.handle = buf->handle;

    ret = drmIoctl(drm_dev.fd, DRM_IOCTL_MODE_DESTROY_DUMB, &arg);
    if (ret)
        aw_logw("failed to destroy dumb buffer\n");

    return 0;
}
#endif

/**
  @return
    0: success to wait vsync event.
    -1: wait fail, maybe event is not DRM_EVENT_VBLANK.
*/
static int drm_wait_vsync(void)
{
    int result = 0;
    int ret;
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(drm_dev.fd, &fds);

    int nMilliSec = 1000;   //unit:ms
    struct timeval tv;
    tv.tv_sec = nMilliSec / 1000;
    tv.tv_usec = (nMilliSec % 1000) * 1000;

    do
    {
        ret = select(drm_dev.fd + 1, &fds, NULL, NULL, &tv);
    } while (ret == -1 && errno == EINTR);

    if (ret > 0)
    {
        if (FD_ISSET(drm_dev.fd, &fds))
        {
            int eventRet = drmHandleEvent(drm_dev.fd, &drm_dev.drm_event_ctx);
            if (0 == eventRet)
            {
                if (bVsyncFlag)
                {
                    bVsyncFlag = false;
                    result = 0;
                }
                else
                {
                    aw_logd("drm event is not DRM_EVENT_VBLANK");
                    result = -1;
                }
            }
            else
            {
                aw_loge("fatal error! drm handle event fail[%d]!", eventRet);
                result = -1;
            }
        }
        else
        {
            aw_loge("fatal error! check drm dev fd[%d]!", drm_dev.fd);
            result = -1;
        }
    }
    else if (0 == ret)
    {
        aw_logw("drm select timeout");
        result = -1;
    }
    else
    {
        aw_loge("fatal error! drm select failed: %s", strerror(errno));
        result = -1;
    }

    return result;
}

void drm_get_sizes(int *width, int *height, uint32_t *dpi)
{
    if (width)
        *width = drm_dev.width;

    if (height)
        *height = drm_dev.height;

    if (dpi && drm_dev.mmWidth)
        *dpi = DIV_ROUND_UP(drm_dev.width * 25400, drm_dev.mmWidth * 1000);
}

int drm_init(void)
{
    int ret = 0;

    ret = drm_setup();
    if (ret)
    {
        if (drm_dev.fd >= 0)
        {
            close(drm_dev.fd);
            drm_dev.fd = -1;
        }
        return ret;
    }

    aw_logd("DRM subsystem and buffer mapped successfully\n");
    return ret;
}

int drm_exit()
{
    int ret = 0;

    //ret = drm_free_dumb(buf);

    if (drm_dev.req != NULL)
    {
        aw_loge("fatal error! drm req not NULL?");
    }
    if (drm_dev.crtc != NULL)
    {
        drmModeFreeCrtc(drm_dev.crtc);
        drm_dev.crtc = NULL;
    }
    if (drm_dev.conn != NULL)
    {
        drmModeFreeConnector(drm_dev.conn);
        drm_dev.conn = NULL;
    }
    int i;
    for (i = 0; i < drm_dev.count_crtc_props; i++)
    {
        drmModeFreeProperty(drm_dev.crtc_props[i]);
        drm_dev.crtc_props[i] = NULL;
    }
    drm_dev.count_crtc_props = 0;
    for (i = 0; i < drm_dev.count_conn_props; i++)
    {
        drmModeFreeProperty(drm_dev.conn_props[i]);
        drm_dev.conn_props[i] = NULL;
    }
    drm_dev.count_conn_props = 0;
    if (drm_dev.pPlaneRes != NULL)
    {
        drmModeFreePlaneResources(drm_dev.pPlaneRes);
        drm_dev.pPlaneRes = NULL;
    }
    if (drm_dev.pRes != NULL)
    {
        drmModeFreeResources(drm_dev.pRes);
        drm_dev.pRes = NULL;
    }

    if (drm_dev.fd >= 0)
    {
        close(drm_dev.fd);
        drm_dev.fd = -1;
    }
    drm_dev.bModeSet = false;

    return ret;
}

//static int buf_first = 1;
//static struct drm_buffer drm_fbuf;

static int string2int(const char *str)
{
    int ret = 0;
    if ((str[0] == '0') && (str[1] == 'x') || (str[1] == 'X'))
        sscanf(str,"%x",&ret);
    else
        ret = atoi(str);
    return ret;
}

/**
  request video layer.

  @param hlay indicate which video layer to request.

  @return
    0: success
    -1: fail
*/
static int LayerRequest(unsigned int hlay)
{
    int ret = 0;
    int ch = HD2CHN(hlay);
    int id = HD2LYL(hlay);
    if (!(mLayerStatus[ch][id] & LAYER_STATUS_REQUESTED))
    {
        mLayerStatus[ch][id] |= LAYER_STATUS_REQUESTED;
    }
    else
    {
        aw_loge("fatal error! videoLayer[%d] already requested,status:0x%x!", hlay, mLayerStatus[ch][id]);
        ret = -1;
    }
    return ret;
}

/**
  release video layer.

  @param hlay indicate which video layer to release.

  @return
    0: success
    -1: fail
*/
static int LayerRelease(unsigned int hlay)
{
    int ret = 0;
    int chn = HD2CHN(hlay);
    int lyl = HD2LYL(hlay);
    if (chn >= 0 && lyl >= 0 && mLayerStatus[chn][lyl])
        mLayerStatus[chn][lyl] = 0;

    return ret;
}

static void *DrmCompositorThread(void *pThreadData)
{
    struct drm_dev *pDrmDev = (struct drm_dev *)pThreadData;
    libuapiMessage stMsg;
    int ret;

    aw_logv("DrmCompositor Thread start to run");
    char strThreadName[32];
    snprintf(strThreadName, sizeof(strThreadName), "DrmCompositorThread");
    prctl(PR_SET_NAME, (unsigned long)strThreadName, 0, 0, 0);

    int cnt;

    while (1)
    {
PROCESS_MESSAGE:
        if (0 == libuapiMessageQueue_GetMessage(pDrmDev->pDrmCompositorMessageQueue, &stMsg))
        {
            aw_logv("get_message cmd:%d", stMsg.msgId);
            // State transition command
            if (DrmCompositorMsgType_SetState == stMsg.msgId)
            {
                if (NULL == stMsg.pReply)
                {
                    aw_loge("fatal error! set state message must has reply!");
                }
                if (pDrmDev->eDrmCompositorState == (DrmCompositorState)stMsg.para0)
                {
                    aw_logd("DrmCompositor already in state:%d", pDrmDev->eDrmCompositorState);
                    stMsg.pReply->ReplyResult = 0;
                }
                else
                {
                    switch (stMsg.para0)
                    {
                        case DrmCompositorState_Idle:
                        {
                            if (DrmCompositorState_Executing == pDrmDev->eDrmCompositorState)
                            {
                                aw_logv("DrmCompositor: executing->idle");
                                pDrmDev->eDrmCompositorState = DrmCompositorState_Idle;
                                stMsg.pReply->ReplyResult = 0;
                            }
                            else
                            {
                                aw_loge("fatal error! wrong state:%d!", pDrmDev->eDrmCompositorState);
                                stMsg.pReply->ReplyResult = -1;
                            }
                            break;
                        }
                        case DrmCompositorState_Executing:
                        {
                            if (DrmCompositorState_Idle == pDrmDev->eDrmCompositorState)
                            {
                                aw_logv("DrmCompositor: idle->executing");
                                /* Get current count first */
                                drmVBlank vbl;
                                memset(&vbl, 0, sizeof(vbl));
                                vbl.request.type = DRM_VBLANK_RELATIVE;
                                vbl.request.sequence = 0;
                                ret = drmWaitVBlank(drm_dev.fd, &vbl);
                                if (ret != 0)
                                {
                                    aw_loge("fatal error! drmWaitVBlank (relative) failed ret: %d", ret);
                                }
                                aw_logd("current vblank starting count: %d,%d", vbl.request.sequence, vbl.reply.sequence);

                                drm_dev.stHandlerInfo.nVblCount = 0;
                                drm_dev.stHandlerInfo.StartTm = GetNowUs();
                                /* Queue an event for frame + 1 */
                                vbl.request.type = DRM_VBLANK_RELATIVE | DRM_VBLANK_EVENT;
                                vbl.request.sequence = 1;
                                vbl.request.signal = (unsigned long)&drm_dev.stHandlerInfo;
                                ret = drmWaitVBlank(drm_dev.fd, &vbl);
                                if (ret != 0)
                                {
                                    aw_loge("fatal error! drmWaitVBlank (relative, event) failed ret: %d", ret);
                                }
                                pDrmDev->eDrmCompositorState = DrmCompositorState_Executing;
                                stMsg.pReply->ReplyResult = 0;
                            }
                            else
                            {
                                aw_loge("fatal error! wrong state:%d!", pDrmDev->eDrmCompositorState);
                                stMsg.pReply->ReplyResult = -1;
                            }
                            break;
                        }
                        default:
                        {
                            aw_loge("fatal error! wrong dst state:%d->%d!", pDrmDev->eDrmCompositorState, stMsg.para0);
                            stMsg.pReply->ReplyResult = -1;
                            break;
                        }
                    }
                }
                libuapiSem_Up(&stMsg.pReply->ReplySem);
            }
            else if (DrmCompositorMsgType_AddLayer == stMsg.msgId)
            {
                dispOutPort *pDispOutPort = (dispOutPort *)stMsg.para0;
                DrmVideoLayerInfo *pDrmLayerInfo = (DrmVideoLayerInfo *)pDispOutPort->priv;
                pthread_mutex_lock(&pDrmDev->stVideoLayersLock);
                //insert by ascending order.
                DrmVideoLayerInfo *pEntry;
                bool bInsertFlag = false;
                list_for_each_entry(pEntry, &pDrmDev->VideoLayerList, mList)
                {
                    if (pDrmLayerInfo->pOwner->hlayer < pEntry->pOwner->hlayer)
                    {
                        list_add_tail(&pDrmLayerInfo->mList, &pEntry->mList);
                        bInsertFlag = true;
                        break;
                    }
                    else if (pDrmLayerInfo->pOwner->hlayer == pEntry->pOwner->hlayer)
                    {
                        aw_loge("fatal error! same hlayer[%d], check code!", pDrmLayerInfo->pOwner->hlayer);
                    }
                }
                if (false == bInsertFlag)
                {
                    list_add_tail(&pDrmLayerInfo->mList, &pDrmDev->VideoLayerList);
                    bInsertFlag = true;
                }
                pthread_mutex_unlock(&pDrmDev->stVideoLayersLock);
                stMsg.pReply->ReplyResult = 0;
                libuapiSem_Up(&stMsg.pReply->ReplySem);
            }
            else if (DrmCompositorMsgType_RemoveLayer == stMsg.msgId)
            {
                dispOutPort *pDispOutPort = (dispOutPort *)stMsg.para0;
                DrmVideoLayerInfo *pDrmLayerInfo = (DrmVideoLayerInfo *)pDispOutPort->priv;
                if (NULL == pDrmLayerInfo)
                {
                    aw_loge("fatal error! drm layer[%d] info NULL?", pDispOutPort->hlayer);
                }
                pthread_mutex_lock(&pDrmDev->stVideoLayersLock);
                list_del(&pDrmLayerInfo->mList);
                pthread_mutex_unlock(&pDrmDev->stVideoLayersLock);

                int nVChn = HD2CHN(pDispOutPort->hlayer);
                int nVLyl = HD2LYL(pDispOutPort->hlayer);
                drm_dev.req = drmModeAtomicAlloc();
                if (0 == nVLyl)
                {
                    drm_add_plane_property(pDrmLayerInfo, "CRTC_ID", 0);
                }
                char propName[32] = {0};
                generatePropName(propName, sizeof(propName), "FB_ID", nVLyl);
                drm_add_plane_property(pDrmLayerInfo, propName, 0); //close video layer.
                uint32_t flags = 0;
                ret = drmModeAtomicCommit(drm_dev.fd, drm_dev.req, flags, NULL);
                if (ret)
                {
                    aw_loge("fatal error! drmMode AtomicCommit failed: %s", strerror(errno));
                }
                drmModeAtomicFree(drm_dev.req);
                drm_dev.req = NULL;

                //put all using frames to used frame list.
                pthread_mutex_lock(&pDrmDev->stVideoLayersLock);
                cnt = list_count_nodes(&pDrmLayerInfo->usingFrameList);
                if (cnt > 0)
                {
                    aw_logd("videoLayer[%d] has [%d]using frames to move to used list after close.", pDispOutPort->hlayer, cnt);
                    list_splice_tail_init(&pDrmLayerInfo->usingFrameList, &pDrmLayerInfo->usedFrameList);
                }
                cnt = list_count_nodes(&pDrmLayerInfo->readyFrameList);
                if (cnt > 0)
                {
                    aw_logd("videoLayer[%d] has [%d]ready frames to move to used list after close.", pDispOutPort->hlayer, cnt);
                    list_splice_tail_init(&pDrmLayerInfo->readyFrameList, &pDrmLayerInfo->usedFrameList);
                }
                if (0 == nVLyl)
                {
                    //check if DE-VideoChannel has other layers not be closed, because local layer_0 must be closed last.
                    int nEntryVChn;
                    DrmVideoLayerInfo *pEntry;
                    list_for_each_entry(pEntry, &pDrmDev->VideoLayerList, mList)
                    {
                        nEntryVChn = HD2CHN(pEntry->pOwner->hlayer);
                        if (nEntryVChn == nVChn)
                        {
                            aw_loge("fatal error! videoLayer[%d] must be closed before layer[%d]", pEntry->pOwner->hlayer, pDispOutPort->hlayer);
                        }
                    }
                }
                pthread_mutex_unlock(&pDrmDev->stVideoLayersLock);

                stMsg.pReply->ReplyResult = 0;
                libuapiSem_Up(&stMsg.pReply->ReplySem);
            }
            else if (DrmCompositorMsgType_Stop == stMsg.msgId)
            {
                aw_logd("receive stop message");
                if (pDrmDev->eDrmCompositorState != DrmCompositorState_Idle)
                {
                    aw_loge("fatal error! drm compositor thread will stop in state[%d]", pDrmDev->eDrmCompositorState);
                }
                // Kill thread
                goto EXIT;
            }
            //prior to process message
            goto PROCESS_MESSAGE;
        }

        if (DrmCompositorState_Executing == pDrmDev->eDrmCompositorState)
        {
            if (drm_wait_vsync() != 0)
            {
                continue;
            }
            if (drm_dev.req != NULL)
            {
                aw_loge("fatal error! why drm dev req[%p] is not NULL?", drm_dev.req);
            }
            DrmVideoLayerInfo *pLayer = NULL;
            drm_dev.req = drmModeAtomicAlloc();
            pthread_mutex_lock(&pDrmDev->stVideoLayersLock);
            uint32_t flags = 0;
            bool bSetPropFlag = false;
            // On first Atomic commit, do a modeset
            if (false == drm_dev.bModeSet)
            {
                drm_add_crtc_property("ACTIVE", 1);
                drm_add_conn_property("CRTC_ID", drm_dev.crtc_id);
                drm_add_crtc_property("MODE_ID", drm_dev.blob_id);
                flags |= DRM_MODE_ATOMIC_ALLOW_MODESET;
                drm_dev.bModeSet = true;
                bSetPropFlag = true;
            }
            if (!list_empty(&pDrmDev->VideoLayerList))
            {
                //update every video layer ready frame to drm req.
                list_for_each_entry(pLayer, &pDrmDev->VideoLayerList, mList)
                {
                    DrmFrameInfo *pFrame = NULL;
                    int readyNum = list_count_nodes(&pLayer->readyFrameList);
                    //move last ready frame to using list and display it, other frames are moved to used list.
                    if (readyNum > 0)
                    {
                        if (readyNum > 1)
                        {
                            aw_logw("Be careful! drm layer[%d] ready frame num[%d] > 1?", pLayer->pOwner->hlayer, readyNum);
                        }
                        pFrame = list_last_entry(&pLayer->readyFrameList, DrmFrameInfo, mList);
                        list_move_tail(&pFrame->mList, &pLayer->usingFrameList);
                        if (!list_empty(&pLayer->readyFrameList))
                        {
                            list_splice_tail_init(&pLayer->readyFrameList, &pLayer->usedFrameList);
                        }

                        int nLocalLyl = HD2LYL(pLayer->pOwner->hlayer);
                        if (0 == nLocalLyl)
                        {
                            uint32_t nPlaneCrtcId;
                            if (pLayer->pOwner->enable)
                            {
                                nPlaneCrtcId = drm_dev.crtc_id;
                            }
                            else
                            {
                                nPlaneCrtcId = 0; //if close local_layer0, need set plane crtc_id to 0.
                                //aw_logd("drm Layer[%d] disable, crtc_id change %d->%d", pLayer->pOwner->hlayer, drm_dev.crtc_id, nPlaneCrtcId);
                            }
                            drm_add_plane_property(pLayer, "CRTC_ID", nPlaneCrtcId);
                            //zorder is for video channel, so we only see local_layer0 of every video channel.
                            drm_add_plane_property(pLayer, "zpos", pLayer->videoChannelZorder);
                            //alpha is for video channel too. drm alpha scope is:[0,65535], so need convert.
                            drm_add_plane_property(pLayer, "alpha", pLayer->alphaValue*0xFFFF/0xFF);
                            //color space, color range, color tranfer is for video channel too.
                            enum de_color_space eDeColorSpace = convertVcolor_space2de_color_space(pFrame->stVideoParam.srcInfo.color_space);
                            drm_add_plane_property(pLayer, "COLOR_SPACE", eDeColorSpace);
                            enum de_color_range eDeColorRange = convertVColorRangeE2de_color_range(pFrame->stVideoParam.srcInfo.color_range);
                            drm_add_plane_property(pLayer, "COLOR_RANGE", eDeColorRange);
                            enum de_eotf eDeColorTransfer = convertVColorTransferE2de_eotf(pFrame->stVideoParam.srcInfo.color_transfer);
                            drm_add_plane_property(pLayer, "EOTF", eDeColorTransfer);
                        }
                        char propName[32] = {0};
                        generatePropName(propName, sizeof(propName), "FB_ID", nLocalLyl);
                        uint32_t fbHandle;
                        if (pLayer->pOwner->enable)
                        {
                            fbHandle = pFrame->fbHandle;
                        }
                        else
                        {
                            fbHandle = 0; //0 means close video layer.
                            //aw_logd("drm Layer[%d] disable, fbHandle change %d->%d", pLayer->pOwner->hlayer, pFrame->fbHandle, fbHandle);
                        }
                        drm_add_plane_property(pLayer, propName, fbHandle);

                        generatePropName(propName, sizeof(propName), "SRC_X", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pFrame->stVideoParam.srcInfo.crop_x << 16);

                        generatePropName(propName, sizeof(propName), "SRC_Y", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pFrame->stVideoParam.srcInfo.crop_y << 16);

                        generatePropName(propName, sizeof(propName), "SRC_W", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pFrame->stVideoParam.srcInfo.crop_w << 16);

                        generatePropName(propName, sizeof(propName), "SRC_H", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pFrame->stVideoParam.srcInfo.crop_h << 16);

                        generatePropName(propName, sizeof(propName), "CRTC_X", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pLayer->pOwner->rect.x);

                        generatePropName(propName, sizeof(propName), "CRTC_Y", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pLayer->pOwner->rect.y);

                        generatePropName(propName, sizeof(propName), "CRTC_W", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pLayer->pOwner->rect.width);

                        generatePropName(propName, sizeof(propName), "CRTC_H", nLocalLyl);
                        drm_add_plane_property(pLayer, propName, pLayer->pOwner->rect.height);

                        bSetPropFlag = true;
                    }
                }
            }
            pthread_mutex_unlock(&pDrmDev->stVideoLayersLock);
            if (bSetPropFlag)
            {
                ret = drmModeAtomicCommit(drm_dev.fd, drm_dev.req, flags, NULL);
                if (ret)
                {
                    aw_loge("fatal error! drm layer[%d] drmMode AtomicCommit failed: %s, ret:%d", pLayer->pOwner->hlayer, strerror(errno),
                        ret);
                }
            }
            drmModeAtomicFree(drm_dev.req);
            drm_dev.req = NULL;

            //put using frame to used frame list.
            pthread_mutex_lock(&pDrmDev->stVideoLayersLock);
            list_for_each_entry(pLayer, &pDrmDev->VideoLayerList, mList)
            {
                cnt = list_count_nodes(&pLayer->usingFrameList);
                if (cnt > 1)
                {
                    //aw_logd("drm videoLayer[%d] has [%d]usingFrames to move to usedlist", pLayer->pOwner->hlayer, cnt-1);
                    DrmFrameInfo *pFrame, *pTmp;
                    list_for_each_entry_safe(pFrame, pTmp, &pLayer->usingFrameList, mList)
                    {
                        if (list_is_last(&pFrame->mList, &pLayer->usingFrameList))
                        {
                            break;
                        }
                        list_move_tail(&pFrame->mList, &pLayer->usedFrameList);
                    }
                    if (pLayer->pCallback != NULL)
                    {
                        pthread_mutex_unlock(&pDrmDev->stVideoLayersLock);
                        //to prevent deadlock with upper user, unlock before callback.
                        pLayer->pCallback(pLayer->pCbAppData, dispOutPortEvent_UsedFrameReady, 0, 0, NULL);
                        pthread_mutex_lock(&pDrmDev->stVideoLayersLock);
                    }
                }
                //cnt = list_count_nodes(&pLayer->usedFrameList);
                //aw_logd("used frame list has [%d]frames", cnt);
            }
            pthread_mutex_unlock(&pDrmDev->stVideoLayersLock);
        }
        else
        {
            aw_logv("wait message");
            libuapiMessageQueue_WaitMessage(pDrmDev->pDrmCompositorMessageQueue, 5000);
        }
    }
EXIT:
    aw_logd("DrmCompositor thread stopped");
    return (void*)0;
}

/**
  drm driver request local layer_0 in video channel must be enable first, then local layer_1 and other local layers can
  be enabled. so we will check video layer id here, if video layer is the first layer in video channel, it must be
  layer_0.

  @param rect
    dst display area in display device.

  @return
    0: success
    -1: fail
*/
int DispInit(void *hdl, int enable, int rotate, VoutRect *rect)
{
    int result = 0;
    int ret;
    int hlay;
    int ch, id;
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    //hlay = LayerRequest(&ch, &id);
    //vout_hd->hlayer = hlay;
    vout_hd->enable = enable;
    vout_hd->rotate = (rotateDegree) rotate;
    vout_hd->rect.x = rect->x;
    vout_hd->rect.y = rect->y;
    vout_hd->rect.width = rect->width;
    vout_hd->rect.height = rect->height;
    //vout_hd->pMemops = GetMemAdapterOpsS();
    //SunxiMemOpen(vout_hd->pMemops);
    //ret = drm_init();

    //check if this video layer is first layer in video channel, if it is, it must be local layer_0.
    int nVChn = HD2CHN(vout_hd->hlayer);
    int nVLyl = HD2LYL(vout_hd->hlayer);
    bool bPermitFlag = false;
    pthread_mutex_lock(&drm_dev.stVideoLayersLock);
    DrmVideoLayerInfo *pEntry;
    list_for_each_entry(pEntry, &drm_dev.VideoLayerList, mList)
    {
        if (pEntry->nPlaneIdx == nVChn)
        {
            if (0 == nVLyl)
            {
                aw_loge("fatal error! videoLayer[%d] must be enable first in videoChn[%d], but layer[%d] is first!", vout_hd->hlayer,
                    nVChn, pEntry->pOwner->hlayer);
            }
            bPermitFlag = true;
            break;
        }
    }
    if (false == bPermitFlag)
    {
        if (0 == nVLyl)
        {
            bPermitFlag = true;
        }
        else
        {
            aw_loge("fatal error! videoLayer[%d] is not first layer in videoChn[%d]", vout_hd->hlayer, nVChn);
        }
    }
    pthread_mutex_unlock(&drm_dev.stVideoLayersLock);
    if (false == bPermitFlag)
    {
        return -1;
    }
    //send message to drmCompositor thread, to find drm plane.
    libuapiMessage stMsg;
    InitlibuapiMessage(&stMsg);
    stMsg.msgId = DrmCompositorMsgType_AddLayer;
    stMsg.para0 = (int)hdl;
    stMsg.pReply = CreatelibuapiMessageReply();
    ret = libuapiMessageQueue_PutMessage(drm_dev.pDrmCompositorMessageQueue, &stMsg);
    if (ret != 0)
    {
        aw_loge("fatal error! message queue put message fail:%d", ret);
    }
    //wait state to executing.
    while(1)
    {
        ret = libuapiSem_DownTimedwait(&stMsg.pReply->ReplySem, 5000);
        if(ret != 0)
        {
            aw_loge("fatal error! wait add drm video layer fail:%d", ret);
        }
        else
        {
            break;
        }
    }
    aw_logd("receive add drm video layer ret: %d!", stMsg.pReply->ReplyResult);
    result = stMsg.pReply->ReplyResult;
    DeletelibuapiMessageReply(stMsg.pReply);
    stMsg.pReply = NULL;

    return result;
}

/**
  @return
    0: success
    -1: fail
*/
int DispDeinit(void *hdl)
{
    int result = 0;
    int ret = 0;
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    //ret = drm_exit();
    //LayerRelease(vout_hd->hlayer);
    //SunxiMemClose(vout_hd->pMemops);

    //send message to drmCompositor thread, to remove drm plane.
    libuapiMessage stMsg;
    InitlibuapiMessage(&stMsg);
    stMsg.msgId = DrmCompositorMsgType_RemoveLayer;
    stMsg.para0 = (int)hdl;
    stMsg.pReply = CreatelibuapiMessageReply();
    ret = libuapiMessageQueue_PutMessage(drm_dev.pDrmCompositorMessageQueue, &stMsg);
    if (ret != 0)
    {
        aw_loge("fatal error! message queue put message fail:%d", ret);
    }
    //wait state to executing.
    while(1)
    {
        ret = libuapiSem_DownTimedwait(&stMsg.pReply->ReplySem, 5000);
        if(ret != 0)
        {
            aw_loge("fatal error! wait remove drm video layer fail:%d", ret);
        }
        else
        {
            break;
        }
    }
    aw_logd("receive remove drm video layer[%d] ret: %d!", vout_hd->hlayer, stMsg.pReply->ReplyResult);
    result = stMsg.pReply->ReplyResult;
    DeletelibuapiMessageReply(stMsg.pReply);
    stMsg.pReply = NULL;

    return result;
}

int DispWriteData(void *hdl, void *data, int size, videoParam *param)
{
    aw_loge("fatal error! drmCompositor not support");
    return -1;
}

int DispDequeue(void *hdl, renderBuf *rBuf)
{
    aw_loge("fatal error! drmCompositor not support");
    return -1;
}

/**
  @param size frame buf size.
  @return
    0: success
    -1: fail
*/
int DispQueueToDisplay(void *hdl, int size, videoParam *param, renderBuf *rBuf)
{
    int result = 0;
    int ret;
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    int cnt;

    uint32_t primeHandle;
    ret = drmPrimeFDToHandle(drm_dev.fd, rBuf->fd, &primeHandle);
    if (ret)
    {
        aw_loge("fatal error! drmPrime FDToHandle failed: %s (errno %d), %d-%d", strerror(errno), errno, drm_dev.fd, rBuf->fd);
        return -1;
    }
    pthread_mutex_lock(&drm_dev.stVideoLayersLock);
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)vout_hd->priv;
    DrmFrameInfo *pEntry;
    bool bMatch = false;
    list_for_each_entry(pEntry, &pLayer->idleFrameList, mList)
    {
        if (pEntry->primeHandle == primeHandle)
        {
            bMatch = true;
            break;
        }
    }
    //if not find frame, find a uninit frame.
    if (false == bMatch)
    {
        list_for_each_entry(pEntry, &pLayer->idleFrameList, mList)
        {
            if (-1 == pEntry->primeHandle)
            {
                pEntry->primeHandle = primeHandle;
                bMatch = true;
                break;
            }
        }
        if (false == bMatch)
        {
            aw_logw("Be careful! videoLayer[%d] has no unused idle frame, malloc one", pLayer->pOwner->hlayer);
            pEntry = CreateDrmFrameInfo();
            if (NULL == pEntry)
            {
                aw_loge("fatal error! malloc fail");
            }
            pEntry->primeHandle = primeHandle;
            list_add_tail(&pEntry->mList, &pLayer->idleFrameList);
            bMatch = true;
        }
    }
    if (bMatch)
    {
        if (pEntry->stRenderBuf.fd != 0 && pEntry->stRenderBuf.fd != rBuf->fd)
        {
            aw_loge("fatal error! renderBuf fd is not same:%d!=%d, maybe dup?", pEntry->stRenderBuf.fd, rBuf->fd);
        }
        pEntry->stRenderBuf = *rBuf;
        pEntry->stVideoParam = *param;
        if (-1 == pEntry->fbHandle)
        {
            uint32_t handles[4] = {0}, pitches[4] = {0}, offsets[4] = {0};
            // create framebuffer object from prime handle.
            int nPlaneNum = getPlaneNumOfVideoPixelFormat(pEntry->stVideoParam.srcInfo.format);

            if (nPlaneNum == 1)
            {
                int nStride = pEntry->stVideoParam.srcInfo.nStride[0];
                handles[0] = pEntry->primeHandle;
                pitches[0] = nStride;
                offsets[0] = 0;
            }
            else if (nPlaneNum == 2)
            {
                int nYStride = pEntry->stVideoParam.srcInfo.nStride[0];
                if (0 == nYStride)
                {
                    nYStride = pEntry->stVideoParam.srcInfo.w;
                }
                int nUVStride = pEntry->stVideoParam.srcInfo.nStride[1];
                if (0 == nUVStride)
                {
                    nUVStride = nYStride;
                }
                handles[0] = pEntry->primeHandle;
                pitches[0] = nYStride; //unit:bytes
                offsets[0] = 0;
                handles[1] = pEntry->primeHandle;
                pitches[1] = nUVStride;
                offsets[1] = pEntry->stRenderBuf.u_phaddr - pEntry->stRenderBuf.y_phaddr; //pitches[0] * pEntry->stVideoParam.srcInfo.h;
            }
            else if (nPlaneNum == 3)
            {
                int nYStride = pEntry->stVideoParam.srcInfo.nStride[0];
                if (0 == nYStride)
                {
                    nYStride = pEntry->stVideoParam.srcInfo.w;
                }
                int nUStride = pEntry->stVideoParam.srcInfo.nStride[1];
                if (0 == nUStride)
                {
                    nUStride = nYStride/2;
                }
                int nVStride = pEntry->stVideoParam.srcInfo.nStride[2];
                if (0 == nVStride)
                {
                    nVStride = nYStride/2;
                }
                handles[0] = pEntry->primeHandle;
                pitches[0] = nYStride; //unit:bytes
                offsets[0] = 0;
                handles[1] = pEntry->primeHandle;
                pitches[1] = nUStride;
                offsets[1] = pEntry->stRenderBuf.u_phaddr - pEntry->stRenderBuf.y_phaddr; //pitches[0] * pEntry->stVideoParam.srcInfo.h;
                handles[2] = pEntry->primeHandle;
                pitches[2] = nVStride;
                //offsets[2] = pitches[0] * pEntry->stVideoParam.srcInfo.h + pitches[1] * pEntry->stVideoParam.srcInfo.h/2;
                offsets[2] = pEntry->stRenderBuf.v_phaddr - pEntry->stRenderBuf.y_phaddr;
            }
            uint32_t drmFourcc = convertVideoPixelFormat2DrmFormat(pEntry->stVideoParam.srcInfo.format);
            int j;
            for (j = 0; j < pLayer->plane->count_formats; ++j)
            {
                if (pLayer->plane->formats[j] == drmFourcc)
                    break;
            }
            if (j == pLayer->plane->count_formats)
            {
                aw_loge("fatal error! videoLayer[%d] not support drmFourcc[0x%x]", vout_hd->hlayer, drmFourcc);
                for (j = 0; j < pLayer->plane->count_formats; ++j)
                {
                    aw_loge("videoLayer[%d] support drmFourcc[%d]:[0x%x]", vout_hd->hlayer, j, pLayer->plane->formats[j]);
                }
            }
            ret = drmModeAddFB2(drm_dev.fd, pEntry->stVideoParam.srcInfo.w, pEntry->stVideoParam.srcInfo.h, drmFourcc, handles,
                pitches, offsets, &pEntry->fbHandle, 0);
            if (ret)
            {
                aw_loge("fatal error! drmMode AddFB2 fail:%d", ret);
            }
            if (pLayer->fourcc != drmFourcc)
            {
                if (pLayer->fourcc != 0)
                {
                    aw_loge("fatal error! videoLayer[%d] pixelFormat change[0x%x->0x%x]", pLayer->pOwner->hlayer, pLayer->fourcc,
                        drmFourcc);
                }
                pLayer->fourcc = drmFourcc;
            }
        }
        else
        {
            uint32_t drmFourcc = convertVideoPixelFormat2DrmFormat(pEntry->stVideoParam.srcInfo.format);
            if (pLayer->fourcc != drmFourcc)
            {
                aw_loge("fatal error! videoLayer[%d] pixelFormat change[0x%x->0x%x]", pLayer->pOwner->hlayer, pLayer->fourcc,
                    drmFourcc);
            }
        }
        list_move_tail(&pEntry->mList, &pLayer->readyFrameList);
        result = 0;
    }
    else
    {
        cnt = list_count_nodes(&pLayer->idleFrameList);
        aw_loge("fatal error! no match frame in idleList of [%d]nodes", cnt);
        result = -1;
    }
    pthread_mutex_unlock(&drm_dev.stVideoLayersLock);
    return result;
}

int DispSetEnable(void *hdl, int enable)
{
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    vout_hd->enable = enable;
    return 0;
}

/**
  dst display area in screen.
*/
int DispSetRect(void *hdl, VoutRect *rect)
{
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    pthread_mutex_lock(&drm_dev.stVideoLayersLock);
    vout_hd->rect.x = rect->x;
    vout_hd->rect.y = rect->y;
    vout_hd->rect.width = rect->width;
    vout_hd->rect.height = rect->height;
    pthread_mutex_unlock(&drm_dev.stVideoLayersLock);
    return 0;
}

static int DispSetRectFake(void *hdl, VoutRect *rect)
{
    return DispSetRect(hdl, rect);
}

int DispSetRotateAngel(void *hdl, int degree)
{
    int ret = 0;
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    rotateDegree rot_deg = (rotateDegree) degree;

    /*unsigned long args[4]={0};
     args[0] = SCREEN_0;
     args[1] = degree;
     ret = ioctl(vout_hd->disp_fd, DISP_ROTATION_SW_SET_ROT, args);
     */
    vout_hd->rotate = rot_deg;

    return ret;
}

int DispGetScreenWidth(void *hdl)
{
    unsigned int width = 0;
    drm_get_sizes(&width, NULL, NULL);
    return width;
}

int DispGetScreenHeight(void *hdl)
{
    unsigned int height = 0;
    drm_get_sizes(NULL, &height, NULL);
    return height;
}

int DispSetRoute(void *hdl, int route)
{
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    vout_hd->route = (videoSource) route;
    return 0;
}

int DispSetZorder(void *hdl, int zorder)
{
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)vout_hd->priv;
    pLayer->videoChannelZorder = zorder;
    return 0;
}

static int DispGetZorder(void *hdl)
{
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)vout_hd->priv;
    return pLayer->videoChannelZorder;
}

int DispAllocateVideoMem(void *hdl, videoParam *param)
{
    aw_loge("fatal error! drmCompositor not support");
    return -1;
}

int DispFreeVideoMem(void *hdl)
{
    aw_loge("fatal error! drmCompositor not support");
    return -1;
}

static int DispSetSrcRect(void *hdl, VoutRect *src_rect)
{
    aw_loge("fatal error! drmCompositor not support");
    return -1;
}

int DispSetIoctl(void *hdl, unsigned int cmd, unsigned long para)
{
    int ret = 0;
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    DrmVideoLayerInfo *pDrmLayerInfo = (DrmVideoLayerInfo *)vout_hd->priv;
    ret = drmIoctl(vout_hd->disp_fd, cmd, &para);
    if (ret < 0)
    {
        aw_logd("%s: fail to open backlight!\r\n", __func__);
        ret = -2;
        goto errHdl;
    }
    errHdl: return ret;
}

static int DispSetCache(void *hdl, int enable)
{
    aw_loge("fatal error! drmCompositor not support");
    return -1;
}

static int DispGetChannel(void *hdl)
{
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    int channel = 0;
    channel = HD2CHN(vout_hd->hlayer);
    return channel;
}

/**
  get local video layer id.
*/
static int DispGetHlayer(void *hdl)
{
    dispOutPort *vout_hd = (dispOutPort*) hdl;
    int hlayer = HD2LYL(vout_hd->hlayer);
    return hlayer;
}

/**
  return one used render buf, then move it to internal idleList.

  @return
    0: success
    -1: fail
*/
static int DispGetUsedRenderBuf(void *hdl, renderBuf *pRenderBuf)
{
    int result = 0;
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)vout_hd->priv;
    int cnt;

    pthread_mutex_lock(&drm_dev.stVideoLayersLock);
    if (!list_empty(&pLayer->usedFrameList))
    {
        DrmFrameInfo *pFrame = list_first_entry(&pLayer->usedFrameList, DrmFrameInfo, mList);
        *pRenderBuf = pFrame->stRenderBuf;
        list_move_tail(&pFrame->mList, &pLayer->idleFrameList);
    }
    else
    {
        result = -1;
    }
    pthread_mutex_unlock(&drm_dev.stVideoLayersLock);
    return result;
}

static int DispSetAlpha(void *hdl, int alphaValue)
{
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)vout_hd->priv;
    pLayer->alphaValue = alphaValue;
    return 0;
}

static int DispGetAlpha(void *hdl)
{
    dispOutPort *vout_hd = (dispOutPort *)hdl;
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)vout_hd->priv;
    return pLayer->alphaValue;
}

/**
  @return
    0:success
    -1: fail
*/
static int DispRegisterCallback(void *hdl, dispOutPortCallbackType cb, void *pAppData)
{
    DrmVideoLayerInfo *pLayer = (DrmVideoLayerInfo *)(((dispOutPort *)hdl)->priv);
    pLayer->pCallback = cb;
    pLayer->pCbAppData = pAppData;
    return 0;
}

/**
  indicate video layer to init.

  @param index
    video layer id.

  @return
    NULL: fail. maybe hlayer is requested.
*/
dispOutPort* CreateVideoOutport(int index)
{
    int ret;
    pthread_mutex_lock(&drm_dev.stDevLock);
    if (-1 == drm_dev.fd)
    {
        aw_loge("fatal error! why drm dev not init?");
        pthread_mutex_unlock(&drm_dev.stDevLock);
        return NULL;
    }
    ret = LayerRequest(index);
    if (ret != 0)
    {
        aw_loge("fatal error! request layer[%d] fail:%d", index, ret);
        pthread_mutex_unlock(&drm_dev.stDevLock);
        return NULL;
    }
    if (0 == drm_dev.nRefCnt)
    {
        //change state to executing
        libuapiMessage stMsg;
        InitlibuapiMessage(&stMsg);
        stMsg.msgId = DrmCompositorMsgType_SetState;
        stMsg.para0 = DrmCompositorState_Executing;
        stMsg.pReply = CreatelibuapiMessageReply();
        ret = libuapiMessageQueue_PutMessage(drm_dev.pDrmCompositorMessageQueue, &stMsg);
        if (ret != 0)
        {
            aw_loge("fatal error! message queue put message fail:%d", ret);
        }
        //wait state to executing.
        while(1)
        {
            ret = libuapiSem_DownTimedwait(&stMsg.pReply->ReplySem, 5000);
            if(ret != 0)
            {
                aw_loge("fatal error! wait set state fail:%d", ret);
            }
            else
            {
                break;
            }
        }
        aw_logd("receive set state ret: %d!", stMsg.pReply->ReplyResult);
        DeletelibuapiMessageReply(stMsg.pReply);
        stMsg.pReply = NULL;
    }
    drm_dev.nRefCnt++;
    pthread_mutex_unlock(&drm_dev.stDevLock);

    dispOutPort *voutport = (dispOutPort *)calloc(1, sizeof(dispOutPort));
    if (voutport == NULL)
    {
        aw_loge("fatal error! malloc fail");
        return NULL;
    }
    voutport->hlayer = index;
    voutport->rect.x = 0;
    voutport->rect.y = 0;
    voutport->rect.width = drm_dev.width;
    voutport->rect.height = drm_dev.height;
    voutport->init = DispInit;
    voutport->deinit = DispDeinit;
    voutport->writeData = DispWriteData;
    voutport->dequeue = DispDequeue;
    voutport->queueToDisplay = DispQueueToDisplay;
    voutport->setEnable = DispSetEnable;
    voutport->setRect = DispSetRect;
    voutport->setRectFake = DispSetRectFake;
    voutport->setRotateAngel = DispSetRotateAngel;
    voutport->getScreenWidth = DispGetScreenWidth;
    voutport->getScreenHeight = DispGetScreenHeight;
    voutport->setRoute = DispSetRoute;
    voutport->SetZorder = DispSetZorder;
    voutport->getZorder = DispGetZorder;
    voutport->allocateVideoMem = DispAllocateVideoMem;
    voutport->freeVideoMem = DispFreeVideoMem;
    voutport->setSrcRect = DispSetSrcRect;
    voutport->setIoctl = DispSetIoctl;
    voutport->setCache = DispSetCache;
    voutport->getChannel = DispGetChannel;
    voutport->getHlayer = DispGetHlayer;
    voutport->getUsedRenderBuf = DispGetUsedRenderBuf;
    voutport->setAlpha = DispSetAlpha;
    voutport->getAlpha = DispGetAlpha;
    voutport->RegisterCallback = DispRegisterCallback;

    uint32_t nPlaneIdx = HD2CHN(voutport->hlayer);
    /*int idx;
    for (idx = 0; idx < drm_dev.pPlaneRes->count_planes; idx++)
    {
        if (nPlaneId == drm_dev.pPlaneRes->planes[idx])
        {
            break;
        }
    }
    if (idx == drm_dev.pPlaneRes->count_planes)
    {
        aw_loge("fatal error! user plane id[%d]-%d is not exist in drmModePlaneRes count[%d]!", nPlaneId, voutport->hlayer,
            drm_dev.pPlaneRes->count_planes);
        return voutport;
    }*/
    if (nPlaneIdx >= drm_dev.pPlaneRes->count_planes)
    {
        aw_loge("fatal error! user planeIdx[%d]-%d is not exist in drmModePlaneRes count[%d]!", nPlaneIdx, voutport->hlayer,
            drm_dev.pPlaneRes->count_planes);
        return voutport;
    }

    DrmVideoLayerInfo *pDrmLayerInfo = (DrmVideoLayerInfo *)calloc(1, sizeof(DrmVideoLayerInfo));
    if (NULL == pDrmLayerInfo)
    {
        aw_loge("fatal error! malloc fail");
    }
    voutport->priv = (void *)pDrmLayerInfo;
    pDrmLayerInfo->nPlaneIdx = nPlaneIdx;
    pDrmLayerInfo->plane_id = drm_dev.pPlaneRes->planes[nPlaneIdx];
    pDrmLayerInfo->plane = drmModeGetPlane(drm_dev.fd, pDrmLayerInfo->plane_id);
    if (pDrmLayerInfo->plane)
    {
        aw_logd("plane[%d]_objectId[%d]:crtc_id[%d],fb_id[%d],crtc_x/y[%d,%d], possible_crtcs[0x%x]", nPlaneIdx,
            pDrmLayerInfo->plane->plane_id, pDrmLayerInfo->plane->crtc_id, pDrmLayerInfo->plane->fb_id,
            pDrmLayerInfo->plane->crtc_x, pDrmLayerInfo->plane->crtc_y, pDrmLayerInfo->plane->possible_crtcs);
        for (int i=0; i<pDrmLayerInfo->plane->count_formats; i++)
        {
            //drm pixel format is DRM_FORMAT_YUV420, etc.
            aw_logd("plane[%d]_id[%d] support pixelFormat[%d/%d]:0x%x", nPlaneIdx, pDrmLayerInfo->plane->plane_id, i,
                pDrmLayerInfo->plane->count_formats, pDrmLayerInfo->plane->formats[i]);
        }
    }
    else
    {
        aw_loge("fatal error! Cannot get plane of plane id[%d]", pDrmLayerInfo->plane_id);
    }
    if (!(pDrmLayerInfo->plane->possible_crtcs & (1 << drm_dev.crtc_idx)))
    {
        aw_loge("fatal error! videoLayer[%d] plane id[%d] crtc not support[0x%x,%d/%d]", voutport->hlayer,
            pDrmLayerInfo->plane_id, pDrmLayerInfo->plane->possible_crtcs, drm_dev.crtc_idx, drm_dev.pRes->count_crtcs);
    }
    drm_get_plane_props(pDrmLayerInfo);
    INIT_LIST_HEAD(&pDrmLayerInfo->idleFrameList);
    INIT_LIST_HEAD(&pDrmLayerInfo->readyFrameList);
    INIT_LIST_HEAD(&pDrmLayerInfo->usingFrameList);
    INIT_LIST_HEAD(&pDrmLayerInfo->usedFrameList);
    int i;
    for (i = 0; i < 8; i++)
    {
        DrmFrameInfo *pNode = CreateDrmFrameInfo();
        if(NULL == pNode)
        {
            aw_loge("fatal error! malloc fail[%s]!", strerror(errno));
            break;
        }
        list_add_tail(&pNode->mList, &pDrmLayerInfo->idleFrameList);
    }
    pDrmLayerInfo->videoChannelZorder = HD2CHN(voutport->hlayer);
    pDrmLayerInfo->alphaValue = 0xFF;
    pDrmLayerInfo->pOwner = voutport;

    return voutport;
}

int DestroyVideoOutport(dispOutPort *hdl)
{
    int ret;
    if (hdl != NULL)
    {
        if (hdl->priv)
        {
            DrmVideoLayerInfo *pDrmLayerInfo = (DrmVideoLayerInfo *)hdl->priv;
            int cnt;
            //free frame list.
            cnt = list_count_nodes(&pDrmLayerInfo->usedFrameList);
            if (cnt > 0)
            {
                aw_logd("drm layer[%d] has [%d]usedFrames to move to idlelist", hdl->hlayer, cnt);
                list_splice_tail_init(&pDrmLayerInfo->usedFrameList, &pDrmLayerInfo->idleFrameList);
            }
            cnt = list_count_nodes(&pDrmLayerInfo->usingFrameList);
            if (cnt > 0)
            {
                aw_logd("drm layer[%d] has [%d]usingFrames to move to idlelist", hdl->hlayer, cnt);
                list_splice_tail_init(&pDrmLayerInfo->usingFrameList, &pDrmLayerInfo->idleFrameList);
            }
            cnt = list_count_nodes(&pDrmLayerInfo->readyFrameList);
            if (cnt > 0)
            {
                aw_logd("drm layer[%d] has [%d]readyFrames to move to idlelist", hdl->hlayer, cnt);
                list_splice_tail_init(&pDrmLayerInfo->readyFrameList, &pDrmLayerInfo->idleFrameList);
            }
            cnt = 0;
            DrmFrameInfo *pEntry, *pTmp;
            list_for_each_entry_safe(pEntry, pTmp, &pDrmLayerInfo->idleFrameList, mList)
            {
                list_del(&pEntry->mList);
                if (pEntry->fbHandle != -1)
                {
                    ret = drmModeRmFB(drm_dev.fd, pEntry->fbHandle);
                    if (0 == ret)
                    {
                        aw_logd("drm layer[%d] rm fbHandle[%d]", hdl->hlayer, pEntry->fbHandle);
                        pEntry->fbHandle = -1;
                    }
                    else
                    {
                        aw_loge("fatal error! drm layer[%d] rm fbHandle:%d failed: %s (errno %d), ret:%d", hdl->hlayer, pEntry->fbHandle,
                            strerror(errno), errno, ret);
                    }
                }
                if (pEntry->primeHandle != -1)
                {
                    struct drm_gem_close args;
                    memset(&args, 0, sizeof(args));
                    args.handle = pEntry->primeHandle;
                    ret = drmIoctl(drm_dev.fd, DRM_IOCTL_GEM_CLOSE, &args);
                    if (0 == ret)
                    {
                        aw_logd("drm layer[%d] close BufferHandle[%d]", hdl->hlayer, pEntry->primeHandle);
                        pEntry->primeHandle = -1;
                    }
                    else
                    {
                        aw_loge("fatal error! drm layer[%d] close BufferHandle Handle:%d failed: %s (errno %d), ret:%d", hdl->hlayer,
                            pEntry->primeHandle, strerror(errno), errno, ret);
                    }
                }
                DeleteDrmFrameInfo(pEntry);
                cnt++;
            }
            aw_logd("drm layer[%d] free [%d]idleFrames", hdl->hlayer, cnt);
            //free properties
            uint32_t i;
            for (i = 0; i < pDrmLayerInfo->count_plane_props; i++)
            {
                drmModeFreeProperty(pDrmLayerInfo->plane_props[i]);
                pDrmLayerInfo->plane_props[i] = NULL;
            }
            if (pDrmLayerInfo->plane != NULL)
            {
                drmModeFreePlane(pDrmLayerInfo->plane);
                pDrmLayerInfo->plane = NULL;
            }
            free(pDrmLayerInfo);
            pDrmLayerInfo = NULL;
            hdl->priv = NULL;
        }
        LayerRelease(hdl->hlayer);
        free(hdl);

        pthread_mutex_lock(&drm_dev.stDevLock);
        if (drm_dev.nRefCnt > 0)
        {
            drm_dev.nRefCnt--;
            if (0 == drm_dev.nRefCnt)
            {
                if (!list_empty(&drm_dev.VideoLayerList))
                {
                    aw_loge("fatal error! why drm video layer list is not empty?");
                }
                //change state to idle
                libuapiMessage stMsg;
                InitlibuapiMessage(&stMsg);
                stMsg.msgId = DrmCompositorMsgType_SetState;
                stMsg.para0 = DrmCompositorState_Idle;
                stMsg.pReply = CreatelibuapiMessageReply();
                ret = libuapiMessageQueue_PutMessage(drm_dev.pDrmCompositorMessageQueue, &stMsg);
                if (ret != 0)
                {
                    aw_loge("fatal error! message queue put message fail:%d", ret);
                }
                //wait state to idle.
                while(1)
                {
                    ret = libuapiSem_DownTimedwait(&stMsg.pReply->ReplySem, 5000);
                    if(ret != 0)
                    {
                        aw_loge("fatal error! wait set state fail:%d", ret);
                    }
                    else
                    {
                        break;
                    }
                }
                aw_logd("receive set state ret: %d!", stMsg.pReply->ReplyResult);
                DeletelibuapiMessageReply(stMsg.pReply);
                stMsg.pReply = NULL;
            }
        }
        else
        {
            aw_loge("fatal error! drm_dev refCnt[%d] wrong", drm_dev.nRefCnt);
        }
        pthread_mutex_unlock(&drm_dev.stDevLock);
    }

    return 0;
}

/**
  @return
    0: success
    -1: fail
*/
int DrmCompositorInit()
{
    int result = 0;
    int ret;
    pthread_mutex_lock(&drm_dev.stDevLock);
    if (drm_dev.fd >= 0)
    {
        aw_logw("Be careful! drm compositor already init!");
        pthread_mutex_unlock(&drm_dev.stDevLock);
        return 0;
    }
    if (drm_dev.nRefCnt != 0)
    {
        aw_loge("fatal error! drm_dev check refCnt[%d]!=0", drm_dev.nRefCnt);
    }
    ret = drm_init();
    if (0 == ret)
    {
        INIT_LIST_HEAD(&drm_dev.VideoLayerList);
        ret = pthread_mutex_init(&drm_dev.stVideoLayersLock, NULL);
        if (ret != 0)
        {
            aw_loge("fatal error! pthread mutex init fail:%d", ret);
        }
        drm_dev.pDrmCompositorMessageQueue = CreatelibuapiMessageQueue(8);
        if (NULL == drm_dev.pDrmCompositorMessageQueue)
        {
            aw_loge("fatal error! create message queue fail!");
        }
        drm_dev.eDrmCompositorState = DrmCompositorState_Idle;
        ret = pthread_create(&drm_dev.drmCompositorThreadId, NULL, DrmCompositorThread, &drm_dev);
        if (ret != 0)
        {
            aw_loge("fatal error! pthread create fail:%d", ret);
        }
    }
    else
    {
        aw_loge("fatal error! drm init fail[%d]", ret);
        result = -1;
    }
    pthread_mutex_unlock(&drm_dev.stDevLock);
    return result;
}

int DrmCompositorDestroy()
{
    int ret;
    pthread_mutex_lock(&drm_dev.stDevLock);
    if (!list_empty(&drm_dev.VideoLayerList))
    {
        aw_loge("fatal error! why drm video layer list is not empty?");
    }
    if (drm_dev.nRefCnt != 0)
    {
        aw_loge("fatal error! drm_dev refCnt[%d]!=0 when destroy", drm_dev.nRefCnt);
    }
    if (drm_dev.fd < 0)
    {
        aw_logw("Be careful! drm compositor already destroy");
        pthread_mutex_unlock(&drm_dev.stDevLock);
        return 0;
    }
    //stop drmCompositor thread
    libuapiMessage stMsg;
    InitlibuapiMessage(&stMsg);
    stMsg.msgId = DrmCompositorMsgType_Stop;
    ret = libuapiMessageQueue_PutMessage(drm_dev.pDrmCompositorMessageQueue, &stMsg);
    if (ret != 0)
    {
        aw_loge("fatal error! message queue put message fail:%d", ret);
    }
    int nThdRet = 0;
    ret = pthread_join(drm_dev.drmCompositorThreadId, (void**)&nThdRet);
    if (ret != 0)
    {
        aw_loge("fatal error! pthread join fail:%d", ret);
    }
    drm_dev.drmCompositorThreadId = NULL;
    DeletelibuapiMessageQueue(drm_dev.pDrmCompositorMessageQueue);
    drm_dev.pDrmCompositorMessageQueue = NULL;
    drm_dev.eDrmCompositorState = DrmCompositorState_Invalid;
    pthread_mutex_destroy(&drm_dev.stVideoLayersLock);

    ret = drm_exit();
    if (ret != 0)
    {
        aw_loge("fatal error! drm exit fail:%d", ret);
    }
    pthread_mutex_unlock(&drm_dev.stDevLock);
    return 0;
}

/**
  @return
    DRM_MODE_CONNECTOR_LVDS
*/
int DrmCompositorGetConnectorType()
{
    if (drm_dev.fd >= 0)
    {
        return drm_dev.conn->connector_type;
    }
    else
    {
        aw_loge("fatal error! drm compositor is not init");
        return DRM_MODE_CONNECTOR_Unknown;
    }
}

