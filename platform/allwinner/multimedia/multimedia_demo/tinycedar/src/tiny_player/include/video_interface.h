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
#ifndef __VIDEO_INTERFACE_H__
#define __VIDEO_INTERFACE_H__

#include "cdx_config.h"
#include "vdecoder.h"

typedef enum
{
    VIDEO_INPUT_FMT_H264,
    VIDEO_INPUT_FMT_H265,
    VIDEO_INPUT_FMT_MJPEG,
    VIDEO_INPUT_FMT_MAX,
}video_input_format_e;

typedef enum
{
    VIDEO_OUTPUT_FMT_YV12,
    VIDEO_OUTPUT_FMT_NV21,
    VIDEO_OUTPUT_FMT_MAX,
}video_output_format_e;


typedef enum
{
    VIDEO_ERR_RESOLUTION_CHANGE      = -5, /**/
    VIDEO_ERR_NO_BITSTREAM           = -4, /*SPS PPS SEI*/
    VIDEO_ERR_NO_FRAMEBUFFER         = -3, /*The decoder could not request a frame buffer. The request may be too slow*/
    VIDEO_ERR_UNSUPPORT_FORMAT       = -2, /*Unsupported video format*/

    VIDEO_DEC_NO_ERROR                = 0,  /*More decoding information is needed*/
    VIDEO_DEC_NORMAL_FRAME            = 1,  /*P or B frame decoded successfully*/
    VIDEO_DEC_KEY_FRAME               = 2,  /*I frame decoded successfully*/

}video_decoder_status_e;

typedef struct
{
    int x;
    int y;
    int w;
    int h;
}frame_rect_t;

typedef struct
{
    int format;             /*frame format*/
    int width;              /*frame buffer width*/
    int height;             /*frame buffer height*/
    frame_rect_t crop;      /*the position of the real image in the buffer*/
    void *addr[3];          /*frame buffer addr*/
    void *phy_addr[3];          /*frame buffer addr*/
    VideoPicture *h_pic;    /*frame handle,used to release the frame*/
    int fd;
}video_frame_para_t;


/*
****************************************************************************************************
*  Description: -	Create a decoder.
*
*  Parameters:
*   in_fmt		-  	The video format to be decoded. from video_input_format_e
*   out_fmt	    -  	Decoder output format. from video_output_format_e
*   buf_size	-  	Decoder cache size.If set to 0, it will be set by the decoder
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
void* vdecoder_create(int in_fmt, int out_fmt, int buf_size);

/*
****************************************************************************************************
*  Description: -	Set the vertical and horizontal scaling coefficients
*
*  Parameters:
*   v_coef		-  	vertical scaling coefficients,1:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int vdecoder_set_scalerdown(int v_coef, int h_coef);

/*
****************************************************************************************************
*  Description: -	Set the vertical and horizontal scaling coefficients
*
*  Parameters:
*   size		-  	The frame size to be submitted
*
*  Return value:
*   0   		-  	ok
*	others		-	fail frame size is out of Decoder cache size limit
****************************************************************************************************
*/
#if TINA_LINUX_SUPPORT
int vdecoder_set_lbc_mode(int mode, int is_lossy, int is_rcen);
#endif

/*
****************************************************************************************************
*  Description: -	Set the vertical and horizontal scaling coefficients
*
*  Parameters:
*   size		-  	The frame size to be submitted
*
*  Return value:
*   0   		-  	ok
*	others		-	fail frame size is out of Decoder cache size limit
****************************************************************************************************
*/
int vdecoder_set_rotate_mode(int rotate);

/*
****************************************************************************************************
*  Description: -	Check that the current frame can be submitted
*
*  Parameters:
*   size		-  	The frame size to be submitted
*
*  Return value:
*   0   		-  	ok
*	others		-	fail frame size is out of Decoder cache size limit
****************************************************************************************************
*/
int vdecoder_check_frame_size(void *h_vdec, int size);

/*
****************************************************************************************************
*  Description: -	Submit frame data to the decoder
*
*  Parameters:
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
int vdecoder_submit_frame(void *h_vdec, unsigned char *buffer, int length, int is_start, int is_end);

/*
****************************************************************************************************
*  Description: -	Decode frame
*
*  Parameters:
*  video_frame_para_t  - Decoded frame parameters
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int vdecoder_decode_frame(void *h_vdec);

/*
****************************************************************************************************
*  Description: -	Request frame
*
*  Parameters:
*  video_frame_para_t  - Decoded frame parameters
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int vdecoder_request_frame(void *h_vdec, video_frame_para_t *para);

/*
****************************************************************************************************
*  Description: -	Release frame
*
*  Parameters:
*  video_frame_para_t  - Decoded frame parameters
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int vdecoder_release_frame(void *h_vdec, video_frame_para_t *para);

/*
****************************************************************************************************
*  Description: -	Destroy decoder
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int vdecoder_destroy(void *h_vdec);

/*
****************************************************************************************************
*  Description: -	Destroy decoder
*
*  Parameters:
*
*  Return value:
*   0   		-  	ok
*	others		-	fail
****************************************************************************************************
*/
int vdecoder_get_frame_num(void);


#endif
