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
#ifdef __SUNXI_DISPLAY__

#include <stdlib.h>
#include <sys/ioctl.h>
#include "disp_framework.h"

unsigned int mLayerStatus[CHN_NUM][LYL_NUM];

static int LayerConfig(int fd, __disp_cmd_t cmd, unsigned int hlay,
        disp_layer_info *pinfo) {
	unsigned long args[4] = { 0 };
	unsigned int ret = RET_OK;
	args[0] = SCREEN_0;
	args[1] = HD2CHN(hlay);
	args[2] = (unsigned long) pinfo;
	ret = ioctl(fd, cmd, args);
	if (RET_OK != ret) {
		DISP_DBG_LOG("fail to get para\n");
		ret = RET_FAIL;
	}
	return ret;
}

int LayerGetPara(int disp_fd, unsigned int hlay, disp_layer_info *pinfo) {
	return LayerConfig(disp_fd, DISP_CMD_LAYER_GET_INFO, hlay, pinfo);
}

int LayerSetPara(int disp_fd, unsigned int hlay, disp_layer_info *pinfo) {
	return LayerConfig(disp_fd, DISP_CMD_LAYER_SET_INFO, hlay, pinfo);
}

int LayerRequest(int *pCh, int *pId) {
	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);
	int ch;
	int id;
#if defined(LUAPI_LAYER_ALLOC_CHN)
		for (id = 0; id < LYL_NUM; id++) {
			for (ch = 0; ch < CHN_NUM; ch++) {
#else
	for (ch = 0; ch < CHN_NUM; ch++) {
		for (id = 0; id < LYL_NUM; id++) {
#endif
			if (!(mLayerStatus[ch][id] & LAYER_STATUS_REQUESTED)) {
				mLayerStatus[ch][id] |= LAYER_STATUS_REQUESTED;
				goto out;
			}
		}
	}
	out: if ((ch == CHN_NUM) && (id == LYL_NUM)) {
		DISP_DBG_LOG("all layer used.");
		return RET_FAIL;
	}
	*pCh = ch;
	*pId = id;
	DISP_DBG_LOG("requested: ch:%d, id:%d\n", ch, id);
	return HLAY(ch, id);
}

int LayerRelease(int fd, unsigned int hlay) {
	int ret;
	int chn = HD2CHN(hlay);
	int lyl = HD2LYL(hlay);
	ret = disp_layer_off(fd, hlay);
	if (chn >= 0 && lyl >= 0 && mLayerStatus[chn][lyl])
		mLayerStatus[chn][lyl] = 0;

	return ret;
}

int LayerRender(int fd, unsigned int hlay, renderBuf *picture) {
	int ret;
	disp_layer_info config;
	memset(&config, 0, sizeof(disp_layer_info));
	LayerGetPara(fd, hlay, &config);
	config.fb.addr[0] = picture->y_phaddr;
	config.fb.addr[1] = picture->u_phaddr;
	config.fb.addr[2] = picture->v_phaddr;
	ret = LayerSetPara(fd, hlay, &config);
	return ret;
}

int layer_set_src(int fd, unsigned int hlay, SrcInfo *src) {
	disp_layer_info layer_info;
	memset(&layer_info, 0, sizeof(disp_layer_info));
	LayerGetPara(fd, hlay, &layer_info);
	layer_info.fb.size.width = src->w;
	layer_info.fb.size.height = src->h;
	layer_info.fb.src_win.x = src->crop_x;
	layer_info.fb.src_win.y = src->crop_y;
	layer_info.fb.src_win.width = src->crop_w;
	layer_info.fb.src_win.height = src->crop_h;
	DISP_DBG_LOG("src:%d,%d,(%d,%d,%dx%d)\n", src->w, src->h, src->crop_x,
	        src->crop_y, src->crop_w, src->crop_h);
	switch (src->format) {
	case VIDEO_PIXEL_FORMAT_YUV_PLANER_422:
		layer_info.fb.format = DISP_FORMAT_YUV422_P;
		break;
	case VIDEO_PIXEL_FORMAT_YUV_PLANER_444:
		layer_info.fb.format = DISP_FORMAT_YUV444_P;
		break;
	case VIDEO_PIXEL_FORMAT_YUV_PLANER_420:
		layer_info.fb.format = DISP_FORMAT_YUV420_P;
		break;
	case VIDEO_PIXEL_FORMAT_NV21:
		layer_info.fb.format = DISP_FORMAT_YUV420_SP_VUVU;
		break;
	case VIDEO_PIXEL_FORMAT_NV12:
		layer_info.fb.format = DISP_FORMAT_YUV420_SP_UVUV;
		break;
	case VIDEO_PIXEL_FORMAT_YV12:
		layer_info.fb.format = DISP_FORMAT_YUV420_P;
		break;
	case VIDEO_PIXEL_FORMAT_YUV_MB32_420:
		layer_info.fb.format = DISP_FORMAT_YUV420_SP_TILE_UVUV;
		break;
	case VIDEO_PIXEL_FORMAT_YUV_MB32_422:
		layer_info.fb.format = DISP_FORMAT_YUV422_SP_TILE_VUVU;
		break;
	case VIDEO_PIXEL_FORMAT_YUYV:
		layer_info.fb.format = DISP_FORMAT_YUV422_I_YUYV;
		break;
	case VIDEO_PIXEL_FORMAT_ARGB:
		layer_info.fb.format = DISP_FORMAT_ARGB_8888;
		break;
	case VIDEO_PIXEL_FORMAT_RGBA:
		layer_info.fb.format = DISP_FORMAT_RGBA_8888;
		break;
	case VIDEO_PIXEL_FORMAT_ABGR:
		layer_info.fb.format = DISP_FORMAT_ABGR_8888;
		break;
	case VIDEO_PIXEL_FORMAT_BGRA:
		layer_info.fb.format = DISP_FORMAT_BGRA_8888;
		break;
	default:
		layer_info.fb.format = DISP_FORMAT_ARGB_8888;
		break;
	}
	return LayerSetPara(fd, hlay, &layer_info);
}

int layer_set_rect(int fd, unsigned int hlay, VoutRect *view) {
	disp_layer_info layer_info;
	memset(&layer_info, 0, sizeof(disp_layer_info));
	LayerGetPara(fd, hlay, &layer_info);
	layer_info.screen_win.x = view->x;
	layer_info.screen_win.y = view->y;
	layer_info.screen_win.width = view->width;
	layer_info.screen_win.height = view->height;
	DISP_DBG_LOG("screen rect: (%d,%d, %dx%d)\n", view->x, view->y, view->width,
	        view->height);
	return LayerSetPara(fd, hlay, &layer_info);
}

int layer_set_src_rect(int fd, unsigned int hlay, VoutRect *view) {
	disp_layer_info layer_info;
	memset(&layer_info, 0, sizeof(disp_layer_info));
	LayerGetPara(fd, hlay, &layer_info);
	layer_info.fb.src_win.x = view->x;
	layer_info.fb.src_win.y = view->y;
	layer_info.fb.src_win.width = view->width;
	layer_info.fb.src_win.height = view->height;
	return LayerSetPara(fd, hlay, &layer_info);
}

int layer_set_zorder(int fd, unsigned int hlay, int zorder) {
	disp_layer_info config;
	videoZorder layer_zorder = (videoZorder) zorder;
	if ((layer_zorder < VIDEO_ZORDER_TOP)
	        || (layer_zorder < VIDEO_ZORDER_TOP)) {
		DISP_DBG_LOG("(%s)invalid zorder\n", __FUNCTION__);
		return RET_FAIL;
	}
	memset(&config, 0, sizeof(disp_layer_info));
	LayerGetPara(fd, hlay, &config);
	switch (layer_zorder) {
	case VIDEO_ZORDER_TOP:
		config.zorder = ZORDER_MAX;
		break;
	case VIDEO_ZORDER_BOTTOM:
		config.zorder = ZORDER_MIN;
		break;
	default:
		break;
	}
	return LayerSetPara(fd, hlay, &config);
}

int layer_set_colorkey(int fd, unsigned int hlay, unsigned int color) {
	unsigned long args[4] = { 0 };
	int ret = RET_OK;
	disp_color_info ck;
	unsigned int r;
	unsigned int g;
	unsigned int b;
	r = (color >> 16) & 0xff;
	g = (color >> 8) & 0xff;
	b = (color >> 0) & 0xff;
	ck.alpha = 0xff;
	ck.red = r;
	ck.green = g;
	ck.blue = b;
	args[0] = SCREEN_0;
	args[1] = (unsigned long) &ck;
	ioctl(fd, DISP_CMD_SET_COLORKEY, (void*) args);
	if (RET_OK != ret) {
		DISP_DBG_LOG("fail to set colorkey\n");
		ret = RET_FAIL;
	}
	return ret;
}

int layer_set_normal(int fd, unsigned int hlay) {
	disp_layer_info layer_info;
	LayerGetPara(fd, hlay, &layer_info);
	layer_info.fb.src_win.x = 0;
	layer_info.fb.src_win.y = 0;
	layer_info.fb.src_win.width = 1;
	layer_info.fb.src_win.height = 1;
	layer_info.fb.size.width = 1;
	layer_info.fb.size.height = 1;
	layer_info.screen_win.x = 0;
	layer_info.screen_win.y = 0;
	layer_info.screen_win.width = 1;
	layer_info.screen_win.height = 1;
	layer_info.mode = DISP_LAYER_WORK_MODE_NORMAL;
	LayerSetPara(fd, hlay, &layer_info);
	return 0;
}


int DispResize(void *hdl, __disp_fb_t *input_fb, __disp_fb_t *output_fb)
{
	int hdle;
	dispOutPort *vout_hd = (dispOutPort *)hdl;
	unsigned long int args[4]={0};
	__disp_scaler_para_t scaler_para;

	scaler_para.input_fb = *input_fb;

	scaler_para.source_regn.x = 0;
	scaler_para.source_regn.y = 0;
	scaler_para.source_regn.width = scaler_para.input_fb.size.width;
	scaler_para.source_regn.height = scaler_para.input_fb.size.height;
	scaler_para.output_fb = *output_fb;

	args[0] = 0;
	args[1] = 0;
	args[2] = 0;
	args[3] = 0;
	hdle = ioctl(vout_hd->disp_fd, DISP_CMD_SCALER_REQUEST, args);

	args[0] = 0;
	args[1] = hdle;
	args[2] = (unsigned long int)&scaler_para;
	args[3] = 0;
	ioctl(vout_hd->disp_fd, DISP_CMD_SCALER_EXECUTE, args);

	args[0] = 0;
	args[1] = hdle;
	args[2] = 0;
	args[3] = 0;
	hdle = ioctl(vout_hd->disp_fd, DISP_CMD_SCALER_RELEASE, args);
	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);

	return 0;
}

#endif
