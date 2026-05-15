#ifndef _DISP_DRMCOMPOSITOR_H_
#define _DISP_DRMCOMPOSITOR_H_


#include <stdio.h>
#include <string.h>

#include <xf86drm.h>
#include <xf86drmMode.h>
#include <drm_fourcc.h>

#include <base_list_type.h>

#include "libuapi_message_queue.h"
#include <videoOutPort.h>

#define CHN_NUM 3
#define ZORDER_MAX 3
#define ZORDER_MID 1

#define RET_OK 0
#define RET_FAIL (-1)
#define SCREEN_NUM 2
#define SCREEN_0 0
#define SCREEN_1 1
#define SCREEN_1_AND_2 2

#define LYL_NUM 4
#define HLAY(chn, lyl) (chn*LYL_NUM+lyl)
#define HD2CHN(hlay) (hlay/LYL_NUM)
#define HD2LYL(hlay) (hlay%LYL_NUM)

#define ZORDER_MIN 0
#define DISP_DEV_NAME		("/dev/disp")

/*#define DISP_DEBUG*/
#define DISP_CLAR(x)	memset(&(x),  0, sizeof(x))
//static unsigned char DISP_LOG = 0;
//#define DISP_DBG_LOG	 if(DISP_LOG)  printf

//struct drm_buffer {
//	uint32_t handle; //dumb buffer handle
//	uint32_t crop_x, crop_y;
//	uint32_t crop_w, crop_h;
//	uint32_t rect_x, rect_y;
//	uint32_t rect_w, rect_h;
//	uint32_t pitch;
//	uint32_t offset; //Fake offset, ref to drm_mode_map_dumb->offset.
//	unsigned long int size;
//	void * map; //virtual address.
//	uint32_t fb_handle; //frame buffer handle.
//};

typedef struct
{
    renderBuf stRenderBuf;
    videoParam stVideoParam;
    /**
      get dma handle from renderBuf->fd, in local process, prime handle will same if fd point to same dma buf.
    */
    uint32_t primeHandle;
    uint32_t fbHandle; //frame buffer handle. use drmModeAddFB2() to get frame buffer handle.
    struct list_head mList;
} DrmFrameInfo;

typedef enum
{
    DrmCompositorState_Invalid,
    DrmCompositorState_Idle,
    DrmCompositorState_Executing,
} DrmCompositorState;

typedef struct VBlankStatInfo
{
    unsigned int nVblCount;
    int64_t StartTm; //unit:us
} VBlankStatInfo;

struct drm_dev {
    int fd; // "/dev/dri/card0"
    uint32_t conn_id, enc_id, crtc_id, /*plane_id,*/ crtc_idx;
    uint32_t width, height; //dst screen width and height in pixel
    uint32_t zorder;
    uint32_t mmWidth, mmHeight; //dst screen width and height in millimeters
    //uint32_t fourcc;
    drmModeModeInfo mode; //drmModeConnector *conn->modes[0]
    uint32_t blob_id; //indicate property blob to store drmModeModeInfo mode.
    //drmModeCrtc *saved_crtc;
    drmModeAtomicReq *req;
    drmEventContext drm_event_ctx;
    //drmModePlane *plane;
    drmModeCrtc *crtc;
    drmModeConnector *conn;
    //uint32_t count_plane_props;
    uint32_t count_crtc_props;
    uint32_t count_conn_props;
    //drmModePropertyPtr plane_props[128];
    drmModePropertyPtr crtc_props[128];
    drmModePropertyPtr conn_props[128];

    drmModeRes *pRes;
    drmModePlaneResPtr pPlaneRes;

    pthread_mutex_t stDevLock;
    int nRefCnt; //ref count for drm_dev, when refCount decrease to 0, compositor thread turn to idle state.
    struct list_head VideoLayerList; //DrmVideoLayerInfo
    pthread_mutex_t stVideoLayersLock;
    libuapiMessageQueue *pDrmCompositorMessageQueue;
    pthread_t drmCompositorThreadId;
    DrmCompositorState eDrmCompositorState;
    bool bModeSet; //true: a modeset is done. false: not do modeset.

    VBlankStatInfo stHandlerInfo;
};

/**
  when some videoLayers belong to same videoChannel, plane will be same.
  But we still create plane info for every video layer.
*/
typedef struct
{
    uint32_t nPlaneIdx; //equal to videoChannel.
    uint32_t plane_id; //drm object id.
    uint32_t fourcc; //DRM_FORMAT_NV21
    drmModePlane *plane;
    uint32_t count_plane_props;
    drmModePropertyPtr plane_props[128];

    /**
      zorder is for DE-VideoChannel, not video layer. Large value means higher priority.
      one video channel contains several video layers, these video layers' zorder is fixed, localLayer3 > localLayer2...
      default value is same to video channel index.
    */
    int videoChannelZorder;
    /**
      alpha value is used for DE-VideoChannel. So only localLayer0 of DE-VideoChannel will be valid, other local layers
      will be ignored.
      0x00: transparency
      0xFF: opaque
    */
    int alphaValue;

    struct list_head idleFrameList;    //DrmFrameInfo
    struct list_head readyFrameList;
    struct list_head usingFrameList;
    struct list_head usedFrameList;

    dispOutPort *pOwner;
    dispOutPortCallbackType pCallback;
    void *pCbAppData;
    struct list_head mList;
} DrmVideoLayerInfo;

typedef enum {
    DrmCompositorMsgType_SetState,
    DrmCompositorMsgType_Stop,
    DrmCompositorMsgType_AddLayer,
    DrmCompositorMsgType_RemoveLayer,
} DrmCompositorMsgType;

void drm_get_sizes(int *width, int *height, uint32_t *dpi);
int drm_init(void);
int drm_exit();

#endif  /* _DISP_DRMCOMPOSITOR_H_ */

