/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#ifndef DISP_FRAMEWORK_H
#define DISP_FRAMEWORK_H

#include <stdio.h>
#include <string.h>
#include <videoOutPort.h>

#ifdef __SUNXI_DISPLAY__
//#include "sunxi_display_v1.h"
#define CHN_NUM 2
#define ZORDER_MAX 3
#define ZORDER_MID 1

#elif defined (__SUNXI_DISPLAY2__)
typedef unsigned int u32;
typedef int s32;
#include <stdint.h>
#include "sunxi_display2.h"
#define CHN_NUM 3
#define ZORDER_MAX 11
#define ZORDER_MID 5

#elif defined (__SUNXI_DRM__)
#include <xf86drm.h>
#include <xf86drmMode.h>
#include <drm_fourcc.h>
#define CHN_NUM 3
#define ZORDER_MAX 3
#define ZORDER_MID 1
#endif

#define RET_OK 0
#define RET_FAIL (-1)
#define SCREEN_NUM 2
#define SCREEN_0 0
#define SCREEN_1 1
#define SCREEN_1_AND_2 2

#define LYL_NUM 4
#define HLAY(chn, lyl) (chn*4+lyl)
#define HD2CHN(hlay) (hlay/4)
#define HD2LYL(hlay) (hlay%4)

#define ZORDER_MIN 0
#define DISP_DEV_NAME		("/dev/disp")

/*#define DISP_DEBUG*/
#define DISP_CLAR(x)	memset(&(x),  0, sizeof(x))
static unsigned char DISP_LOG = 0;
#define DISP_DBG_LOG	 if(DISP_LOG)  printf

#if defined (__SUNXI_DISPLAY2__)
#ifdef TRANS_DISPBUF_FD
int LayerGetPara(int disp_fd, struct disp_layer_config2 *pinfo, int screen);
int LayerSetPara(int disp_fd, struct disp_layer_config2 *pinfo ,int screen);
#else
int LayerGetPara(int disp_fd, struct disp_layer_config *pinfo, int screen);
int LayerSetPara(int disp_fd, struct disp_layer_config *pinfo, int screen);
#endif
int layer_set_src(int fd, unsigned int hlay, SrcInfo *src,
		renderBuf *picture, int screen);
int LayerRequest(int *pCh, int *pId);
int LayerRelease(int fd, unsigned int hlay, int screen);

#elif defined (__SUNXI_DISPLAY__)
int LayerGetPara(int disp_fd, unsigned int hlay, disp_layer_info *pinfo);
int LayerSetPara(int disp_fd, unsigned int hlay, disp_layer_info *pinfo);
int LayerRequest(int *pCh, int *pId);
int LayerRelease(int fd, unsigned int hlay);
int LayerRender(int fd, unsigned int hlay, renderBuf *picture);
int layer_set_src(int fd, unsigned int hlay, SrcInfo *src);
int layer_set_rect(int fd, unsigned int hlay, VoutRect *view);
int layer_set_src_rect(int fd, unsigned int hlay, VoutRect *view);
int layer_set_zorder(int fd, unsigned int hlay, int zorder);

#elif defined (__SUNXI_DRM__)
struct drm_buffer {
	uint32_t handle;
	uint32_t crop_x, crop_y;
	uint32_t crop_w, crop_h;
	uint32_t rect_x, rect_y;
	uint32_t rect_w, rect_h;
	uint32_t pitch;
	uint32_t offset;
	unsigned long int size;
	void * map;
	uint32_t fb_handle;
};

struct drm_dev {
	int fd;
	uint32_t conn_id, enc_id, crtc_id, plane_id, crtc_idx;
	uint32_t width, height;
	uint32_t zorder;
	uint32_t mmWidth, mmHeight;
	uint32_t fourcc;
	drmModeModeInfo mode;
	uint32_t blob_id;
	drmModeCrtc *saved_crtc;
	drmModeAtomicReq *req;
	drmEventContext drm_event_ctx;
	drmModePlane *plane;
	drmModeCrtc *crtc;
	drmModeConnector *conn;
	uint32_t count_plane_props;
	uint32_t count_crtc_props;
	uint32_t count_conn_props;
	drmModePropertyPtr plane_props[128];
	drmModePropertyPtr crtc_props[128];
	drmModePropertyPtr conn_props[128];
};

int drm_allocate_dumb(uint32_t buf_width, uint32_t buf_height, struct drm_buffer *buf);
int drm_dmabuf_set_plane(struct drm_buffer *buf);
void drm_get_sizes(int *width, int *height, uint32_t *dpi);
int drm_init(void);
int drm_exit(struct drm_buffer *buf);
int LayerRequest(int *pCh, int *pId);
int LayerRelease(unsigned int hlay);


#endif

#endif  /*DISP_FRAMEWORK_H*/
