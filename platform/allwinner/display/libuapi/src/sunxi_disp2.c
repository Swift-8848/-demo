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
#ifdef __SUNXI_DISPLAY2__

#include <stdlib.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include "disp_framework.h"

unsigned int mLayerStatus[CHN_NUM][LYL_NUM];

#ifdef TRANS_DISPBUF_FD
static int LayerConfig(int fd, enum tag_DISP_CMD cmd, struct disp_layer_config2 *pinfo, int screen) {
	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);
	unsigned long args[4] = { 0 };
	unsigned int ret = RET_OK;
	args[0] = screen;
	args[1] = (unsigned long) pinfo;
	args[2] = 1;
	pinfo->info.alpha_mode = 1;
	pinfo->info.alpha_value = 0xFF;
	ret = ioctl(fd, cmd, args);
	if (RET_OK != ret) {
		DISP_DBG_LOG("fail to get para\n");
		ret = RET_FAIL;
	}
	return ret;
}

int LayerGetPara(int disp_fd, struct disp_layer_config2 *pinfo, int screen) {
	return LayerConfig(disp_fd, DISP_LAYER_GET_CONFIG2, pinfo, screen);
}

int LayerSetPara(int disp_fd, struct disp_layer_config2 *pinfo ,int screen) {
	return LayerConfig(disp_fd, DISP_LAYER_SET_CONFIG2, pinfo, screen);
}
#else
static int LayerConfig(int fd, enum tag_DISP_CMD cmd, struct disp_layer_config *pinfo, int screen) {
	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);
	unsigned long args[4] = { 0 };
	unsigned int ret = RET_OK;

	args[0] = SCREEN_0;
	args[1] = (unsigned long) pinfo;
	args[2] = 1;
	ret = ioctl(fd, cmd, args);
	if (RET_OK != ret) {
		DISP_DBG_LOG("fail to get para\n");
		ret = RET_FAIL;
	}
	return ret;
}

int LayerGetPara(int disp_fd, struct disp_layer_config *pinfo, int screen)
{
	return LayerConfig(disp_fd, DISP_LAYER_GET_CONFIG, pinfo, screen);
}

int LayerSetPara(int disp_fd, struct disp_layer_config *pinfo, int screen)
{
	return LayerConfig(disp_fd, DISP_LAYER_SET_CONFIG, pinfo, screen);
}
#endif

int LayerRender(int fd, unsigned int hlay, renderBuf *picture, int screen) {
	int ret;
#ifdef TRANS_DISPBUF_FD
	struct disp_layer_config2 config;
	memset(&config, 0, sizeof(struct disp_layer_config2));
#else
	struct disp_layer_config config;
	memset(&config, 0, sizeof(struct disp_layer_config));
#endif

	config.channel = HD2CHN(hlay);
	config.layer_id = HD2LYL(hlay);
	LayerGetPara(fd, &config, screen);
#ifdef TRANS_DISPBUF_FD
	config.info.fb.fd = picture->fd;
#else
	config.info.fb.addr[0] = picture->y_phaddr;
	config.info.fb.addr[1] = picture->u_phaddr;
	config.info.fb.addr[2] = picture->v_phaddr;
#endif
	ret = LayerSetPara(fd, &config, screen);

	return ret;
}

int layer_set_src(int fd, unsigned int hlay, SrcInfo *src,
        renderBuf *picture, int screen) {
	unsigned long args[4] = { 0 };
#ifdef TRANS_DISPBUF_FD
	struct disp_layer_config2 config;
	memset(&config, 0, sizeof(struct disp_layer_config2));
#else
	struct disp_layer_config config;
	memset(&config, 0, sizeof(struct disp_layer_config));
#endif

	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);

	config.channel = HD2CHN(hlay);
	config.layer_id = HD2LYL(hlay);
	LayerGetPara(fd, &config, screen);

	config.info.fb.crop.x = src->crop_x;
	config.info.fb.crop.y = src->crop_y;
	config.info.fb.crop.width = (src->crop_w);
	config.info.fb.crop.height = (src->crop_h);

	DISP_DBG_LOG("width: 0x%llx, height: 0x%llx", config.info.fb.crop.width,
	        config.info.fb.crop.height);

	config.info.fb.crop.x = config.info.fb.crop.x << 32;
	config.info.fb.crop.y = config.info.fb.crop.y << 32;
	config.info.fb.crop.width = config.info.fb.crop.width << 32;
	config.info.fb.crop.height = config.info.fb.crop.height << 32;

	DISP_DBG_LOG("width: 0x%llx, height: 0x%llx\n", config.info.fb.crop.width,
	        config.info.fb.crop.height);

	config.info.fb.size[0].width = src->w;
	config.info.fb.size[0].height = src->h;
	config.info.fb.color_space = (enum disp_color_space) src->color_space;
	switch (src->format) {
	case VIDEO_PIXEL_FORMAT_YUV_PLANER_420:
		config.info.fb.format = DISP_FORMAT_YUV420_P;
		config.info.fb.size[1].width = src->w / 2;
		config.info.fb.size[1].height = src->h / 2;
		config.info.fb.size[2].width = src->w / 2;
		config.info.fb.size[2].height = src->h / 2;
		break;

	case VIDEO_PIXEL_FORMAT_YV12:
		config.info.fb.format = DISP_FORMAT_YUV420_P;
		config.info.fb.size[1].width = src->w / 2;
		config.info.fb.size[1].height = src->h / 2;
		config.info.fb.size[2].width = src->w / 2;
		config.info.fb.size[2].height = src->h / 2;
		break;

	case VIDEO_PIXEL_FORMAT_NV12:
		config.info.fb.format = DISP_FORMAT_YUV420_SP_UVUV;
		config.info.fb.size[1].width = src->w / 2;
		config.info.fb.size[2].width = src->w / 2;
		config.info.fb.size[1].height = src->h / 2;
		config.info.fb.size[2].height = src->h / 2;
		break;

	case VIDEO_PIXEL_FORMAT_NV21:
		config.info.fb.format = DISP_FORMAT_YUV420_SP_VUVU;
		config.info.fb.size[1].width = src->w / 2;
		config.info.fb.size[2].width = src->w / 2;
		config.info.fb.size[1].height = src->h / 2;
		config.info.fb.size[2].height = src->h / 2;
		break;

	case VIDEO_PIXEL_FORMAT_YUYV:
		config.info.fb.format = DISP_FORMAT_YUV422_I_YUYV;
		config.info.fb.size[1].width = src->w / 2;
		config.info.fb.size[2].width = src->w / 2;
		config.info.fb.size[1].height = src->h / 2;
		config.info.fb.size[2].height = src->h / 2;
		break;

	case VIDEO_PIXEL_FORMAT_YUV_PLANER_422:
		config.info.fb.format = DISP_FORMAT_YUV422_P;
		config.info.fb.size[1].width = src->w / 2;
		config.info.fb.size[2].width = src->w / 2;
		config.info.fb.size[1].height = src->h;
		config.info.fb.size[2].height = src->h;
		break;

	case VIDEO_PIXEL_FORMAT_YUV_PLANER_411:
		config.info.fb.format = DISP_FORMAT_YUV411_P;
		config.info.fb.size[1].width = src->w / 4;
		config.info.fb.size[2].width = src->w / 4;
		config.info.fb.size[1].height = src->h;
		config.info.fb.size[2].height = src->h;
		break;

	default:
		config.info.fb.format = DISP_FORMAT_ARGB_8888;
		config.info.fb.size[1].width = src->w;
		config.info.fb.size[1].height = src->h;
		config.info.fb.size[2].width = src->w;
		config.info.fb.size[2].height = src->h;
		break;
	}
	DISP_DBG_LOG("set fb.format %d %d, color_space %d end\n", src->format,
	        config.info.fb.format, config.info.fb.color_space);

#if defined(CONF_KERNEL_VERSION_4_9) || defined(CONF_KERNEL_VERSION_5_4) || defined(CONF_KERNEL_VERSION_5_10) || defined(CONF_KERNEL_VERSION_5_15) || defined(CONF_KERNEL_VERSION_6_6)
	/* When setting the buffer address in linux4.9, the layer must be enabled,
	 * otherwise the set buffer address will be cleared */
	config.enable = 1;
#endif

#if defined(CONF_KERNEL_VERSION_5_4) || defined(CONF_KERNEL_VERSION_5_10) || defined(CONF_KERNEL_VERSION_5_15) || defined(CONF_KERNEL_VERSION_6_6)
	DISP_DBG_LOG("lbc_mode = %d, width = %d, height = %d", src->lbc_mod, src->w,
	        src->h);
	if (src->lbc_mod > 0) {
		u32 seg_width = 16, seg_height = 4;
		u32 bit_depth = 8;
		u32 cmp_ratio = 0;
		u32 seg_tar_bits, seg_tar_bits_out;
		int y_mode_bits, c_mode_bits, y_data_bits, c_data_bits;
		u32 segline_tar_bits = 0, segline_tar_bits_out;
		int frm_width = src->w;

		if (src->is_10bit_flag == 1) {
			bit_depth = 10;
		}

		if (src->lbc_mod == 1) //1.5x
		        {
			cmp_ratio = 667;
		} else if (src->lbc_mod == 2) //2x
		        {
			cmp_ratio = 500;
		} else if (src->lbc_mod == 3) //2.5x
		        {
			cmp_ratio = 400;
		}

		config.info.fb.lbc_en = 1;
		config.info.fb.lbc_info.is_lossy = src->is_lossy;
		config.info.fb.lbc_info.rc_en = src->rc_en;

		if (config.info.fb.lbc_info.is_lossy) {
			seg_tar_bits = ((seg_width * seg_height * bit_depth * cmp_ratio * 3
			        / 2000) / ALIGN) * ALIGN;
			if (config.info.fb.lbc_info.rc_en == 0) {
				segline_tar_bits = ((frm_width + seg_width - 1) / seg_width)
				        * seg_tar_bits;
			} else if (config.info.fb.lbc_info.rc_en == 1) {
				segline_tar_bits = ((frm_width + seg_width - 1) / seg_width
				        * seg_width * seg_height * bit_depth * cmp_ratio * 3
				        / 2000 + ALIGN - 1) / ALIGN * ALIGN;
			}
		} else {
			y_mode_bits = seg_width / MB_WTH
			        * (CODE_MODE_Y_BITS * 2 + BLK_MODE_BITS);
			c_mode_bits = 2 * (seg_width / 2 / MB_WTH * CODE_MODE_C_BITS);
			y_data_bits = seg_width * seg_height * bit_depth;
			c_data_bits = seg_width * seg_height * bit_depth
			        / 2+ 2 * (seg_width / 2 / MB_WTH) * C_DTS_BITS;
			seg_tar_bits = (y_data_bits + c_data_bits + y_mode_bits
			        + c_mode_bits + ALIGN - 1) / ALIGN * ALIGN;
			segline_tar_bits = ((frm_width + seg_width - 1) / seg_width
			        * seg_width / seg_width) * seg_tar_bits;
		}

#if defined(CONF_KERNEL_VERSION_6_6)
		seg_tar_bits_out = seg_tar_bits;
		segline_tar_bits_out = segline_tar_bits;
#else
		seg_tar_bits_out = seg_tar_bits / 8;
		segline_tar_bits_out = segline_tar_bits / 8;
#endif

		config.info.fb.lbc_info.pitch = segline_tar_bits_out;
		config.info.fb.lbc_info.seg_bit = seg_tar_bits_out;
	} else
		config.info.fb.lbc_en = 0;
#endif
#ifdef TRANS_DISPBUF_FD
	config.info.fb.fd = picture->fd;
#else
	config.info.fb.addr[0] = picture->y_phaddr;
	config.info.fb.addr[1] = picture->u_phaddr;
	config.info.fb.addr[2] = picture->v_phaddr;
#endif

	return LayerSetPara(fd, &config, screen);
}

int LayerRequest(int *pCh, int *pId) {
	DISP_DBG_LOG("(%s %d)\n", __FUNCTION__, __LINE__);
	int ch;
	int id;
	{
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

static int LayerClose(int fd, unsigned int hlay, int screen) {
#ifdef TRANS_DISPBUF_FD
	struct disp_layer_config2 config;
	memset(&config, 0, sizeof(struct disp_layer_config2));
#else
	struct disp_layer_config config;
	memset(&config, 0, sizeof(struct disp_layer_config));
#endif
	config.channel = HD2CHN(hlay);
	config.layer_id = HD2LYL(hlay);
	LayerGetPara(fd, &config, screen);
	config.enable = 0;
	return LayerSetPara(fd, &config, screen);
}

int LayerRelease(int fd, unsigned int hlay, int screen) {
	int chn = HD2CHN(hlay);
	int lyl = HD2LYL(hlay);
	int ret = LayerClose(fd, hlay, screen);
	if (RET_OK == ret) {
		if (chn >= 0 && lyl >= 0 && mLayerStatus[chn][lyl]) {
			mLayerStatus[chn][lyl] = 0;
		}
	}
	return ret;
}

#endif
