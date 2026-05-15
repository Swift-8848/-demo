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
#ifndef __TINY_PLAYER_H__
#define __TINY_PLAYER_H__

#include "video_interface.h"
#include "de_interface.h"
#include "mem_interface.h"

#define VIDEO_CHANNEL_MAX 4

typedef enum
{
    PLAYER_STOP,
    PLAYER_START
}tiny_player_status_e;

typedef enum
{
    TINY_PLAYER_ROTATE_0,
    TINY_PLAYER_ROTATE_90,
    TINY_PLAYER_ROTATE_180,
    TINY_PLAYER_ROTATE_270,
}tiny_player_rotate_e;

typedef struct
{
    layer_info_t         *h_layer[VIDEO_CHANNEL_MAX];
    void                 *h_video[VIDEO_CHANNEL_MAX];
    layer_fb_t			  layer_fb_info[VIDEO_CHANNEL_MAX];
    int                   submit_index;
    unsigned char        *submit_buf;
    int                   submit_len;
    int                   submit_start_flag;
    int                   submit_finish_flag;
    int                   channel_num;
    tiny_player_status_e  status;
    int                   rotate;
#if TINA_LINUX_SUPPORT
    int                   lbc_mode;
    int                   lbc_is_lossy;
    int                   lbc_rcen;
#endif
    layer_rect_t          zoom_rect;
    int                   fps;
}tiny_player_ctrl_t;


/*
****************************************************************************************************
*  Description: -	init video player
*
*  Parameters:
*   chn_num		-  	Number of video streams, Max. 4
*   in_fmt	    -  	The video format to be decoded. from video_input_format_e
*   out_fmt	    -  	Decoder output format. from video_output_format_e
*   buf_size	-  	Decoder cache size.If set to 0, it will be set by the decoder
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_init(int chn_num, int in_fmt, int out_fmt, int buf_size);

/*
****************************************************************************************************
*  Description: -	Set the video rotation Angle
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_set_rotate(tiny_player_rotate_e rotate);

/*
****************************************************************************************************
*  Description: -	Set the video clipping area
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_set_src_rect(int x, int y ,int width, int height);

/*
****************************************************************************************************
*  Description: -	Set the video fps
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_set_fps(int fps);

/*
****************************************************************************************************
*  Description: -	Set the video display area
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
// int tiny_player_set_scn_rect(int x, int y ,int width, int height);

/*
****************************************************************************************************
*  Description: -	start video player
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_start(void);

/*
****************************************************************************************************
*  Description: -	Submit frame data to the decoder
*
*  Parameters:
*   chn_index	-  	Index of video streams
*   buffer		-  	The frame buffer address
*   length		-  	The frame buffer size
*   is_start	-  	Is frame start
*   is_end		-  	Is frame end
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_submit_frame(int chn_index, void *buf, unsigned int len, int is_start, int is_end);

/*
****************************************************************************************************
*  Description: -	stop video player
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_stop(void);

/*
****************************************************************************************************
*  Description: -	destroy video player
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int tiny_player_exit(void);



time_t GetNowUs(void);

#if 0
#define log_inf(fmt, ...) 	do { printf("[%llu] %s line %d," fmt"\n", GetNowUs(), __func__, __LINE__, ##__VA_ARGS__);} while(0)
#define log_dbg(fmt, ...) 	do { printf("[%llu] %s line %d," fmt"\n", GetNowUs(), __func__, __LINE__, ##__VA_ARGS__);} while(0)
#else
#define log_inf(fmt, ...) 	do { printf("[%llu] %s line %d," fmt"\n", GetNowUs(), __func__, __LINE__, ##__VA_ARGS__);} while(0)
#define log_dbg(fmt, ...)
#endif


#endif /*end of __TINY_PLAYER_H__*/
