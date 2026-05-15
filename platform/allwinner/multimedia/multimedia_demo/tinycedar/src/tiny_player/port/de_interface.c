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
/*
 * =====================================================================================
 *
 *       Filename:  de_interface.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  2022年02月25日 15时59分34秒
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#include "de_interface.h"
static int disp_fd;

int do_disp_cmd(int cmd, void *pinfo)
{
    unsigned long args[4] = {0};
	unsigned int ret = 0;

	args[0] = 0;
	args[1] = (unsigned long)pinfo;
	args[2] = 1;
	ret = ioctl(disp_fd, cmd, args);
	if (ret != 0)
    {
		printf("fail to get para\n");
		ret = -1;
	}
    return ret;
}

//初始化显示驱动
int layer_init(void)
{
    disp_fd = open("/dev/disp",O_RDWR);
    return 0;
}

int layer_exit(void)
{
    close(disp_fd);
    return 0;
}

int layer_format_to_de(thumb_format_e format)
{
	int disp_fmt;

	switch (format)
    {
		case THUMB_FORMAT_ARGB:
			disp_fmt = DISP_FORMAT_ARGB_8888;
			break;
        case THUMB_FORMAT_BGR:
            disp_fmt = DISP_FORMAT_BGR_888;
            break;
        case THUMB_FORMAT_ABGR:
            disp_fmt = DISP_FORMAT_ABGR_8888;
            break;
		case THUMB_FORMAT_YUV420:
			disp_fmt = DISP_FORMAT_YUV420_P;
			break;
		default:
			disp_fmt = DISP_FORMAT_ARGB_8888;
			break;
	}
	return disp_fmt;
}

layer_info_t *layer_request_by_mode(layer_mode_e mode)
{
    struct disp_layer_config2 config;
    int i;
    layer_info_t *info = NULL;

    info = malloc(sizeof(layer_info_t));
    if (info == NULL)
    {
        return NULL;
    }
    memset(info,0,sizeof(struct disp_layer_config2));

    if(mode == LAYER_MODE_NORMAL)
    {
        for(i=0;i<4;i++) {
            memset(&config, 0, sizeof(struct disp_layer_config2));
            config.channel  = 1;
            config.layer_id = 0;
            config.enable   = -1;
            do_disp_cmd(DISP_LAYER_GET_CONFIG2, &config);
            if (config.enable == 0) {
                break;
            }
        }
        if (i == 4) {
            free(info);
            return NULL;
        }
    } else if(mode == LAYER_MODE_SCALER) {
		printf("%s %d %s \n", __FILE__, __LINE__, __func__);
        for (i = 0; i < 4; i++) {
            memset(&config, 0, sizeof(struct disp_layer_config2));
            config.channel  = 0;
            config.layer_id = i;
            config.enable   = -1;
            do_disp_cmd(DISP_LAYER_GET_CONFIG2, &config);
			printf("%s %d %s \n", __FILE__, __LINE__, __func__);
            if(config.enable == 0)
            {
				printf("%s %d %s \n", __FILE__, __LINE__, __func__);
                break;
            }
            printf("langaojie i = %d\n",i);
        }
        if(i == 4)
        {
            printf("LAYER_MODE_SCALER\n");
            free(info);
            return NULL;
        }
    }
    {
    	static int index = 0;
		if (index == 0) {
			index = 1;
			printf("%s %d %s channel:%d\n", __FILE__, __LINE__, __func__, config.channel);
		}
    }
    return info;
}

layer_info_t *layer_request_by_id(int channel_id, int layer_id)
{
    layer_info_t *info = NULL;

    info = malloc(sizeof(layer_info_t));
    if(info == NULL)
    {
        return NULL;
    }
    memset(info,0,sizeof(layer_info_t));
    info->channel  = channel_id;
    info->layer_id = layer_id;
    do_disp_cmd(DISP_LAYER_SET_CONFIG2, info);

    return info;
}

int layer_release(layer_info_t *layer)
{
    layer->enable = 0;
    do_disp_cmd(DISP_LAYER_SET_CONFIG2, layer);
    free(layer);
    return 0;
}

int layer_set_enable(layer_info_t *layer, int enable)
{

    layer->enable = enable;

	do_disp_cmd(DISP_LAYER_SET_CONFIG2, layer);
    if(enable == 0)
    {
        usleep(17000);
        do_disp_cmd(DISP_LAYER_SET_CONFIG2, layer);
    }
    return 0;
}

int layer_set_fb(layer_info_t *layer, layer_fb_t *fb)
{
    layer->info.fb.fd             = fb->fd;
    layer->info.fb.size[0].width  = fb->width;
    layer->info.fb.size[0].height = fb->height;
    layer->info.fb.size[1].width  = fb->width;
    layer->info.fb.size[1].height = fb->height;
    layer->info.fb.size[2].width  = fb->width;
    layer->info.fb.size[2].height = fb->height;
    layer->info.fb.format         = fb->format;
	if (layer->info.fb.format == DISP_FORMAT_YUV420_P)
    {
	    layer->info.fb.size[1].width  = fb->width/2;
	    layer->info.fb.size[1].height = fb->height/2;
	    layer->info.fb.size[2].width  = fb->width/2;
	    layer->info.fb.size[2].height = fb->height/2;
	}
    return do_disp_cmd(DISP_LAYER_SET_CONFIG2, layer);
}

int layer_set_src_rect(layer_info_t *layer, layer_rect_t *rect)
{
    layer->info.fb.crop.x = rect->x;
	layer->info.fb.crop.y = rect->y;
	layer->info.fb.crop.width  = rect->width;
	layer->info.fb.crop.height = rect->height;
    layer->info.fb.crop.x = layer->info.fb.crop.x << 32;
	layer->info.fb.crop.y = layer->info.fb.crop.y << 32;
	layer->info.fb.crop.width  = layer->info.fb.crop.width  << 32;
	layer->info.fb.crop.height = layer->info.fb.crop.height << 32;

    return do_disp_cmd(DISP_LAYER_SET_CONFIG2, layer);
}

int layer_set_scn_rect(layer_info_t *layer, layer_rect_t *rect)
{
    layer->info.screen_win.x = rect->x;
	layer->info.screen_win.y = rect->y;
	layer->info.screen_win.width = rect->width;
	layer->info.screen_win.height = rect->height;

    return do_disp_cmd(DISP_LAYER_SET_CONFIG2, layer);
}

int layer_set_cache(int enable)
{
    unsigned long temp = enable;
    return do_disp_cmd(DISP_SHADOW_PROTECT, (void*)temp);
}

int layer_get_lcd_size(int *width, int *height)
{
    unsigned long arg[3] = {0};

    *width  = ioctl(disp_fd, DISP_GET_SCN_WIDTH, (void *)arg);
    *height = ioctl(disp_fd, DISP_GET_SCN_HEIGHT, (void *)arg);
    return 0;
}
