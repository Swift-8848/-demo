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
#ifndef __OPTION_H__
#define __OPTION_H__

#ifdef __cplusplus
extern "C"{
#endif

#define UVC_OPTIONS_MAX_LEN              128
#define UVC_OPTIONS_HELP_MAX_LEN         256
#define UVC_OPTIONS_FILE_PATH_MAX_LEN    100

typedef struct uvc_demo_options
{
    char short_name[UVC_OPTIONS_MAX_LEN];
    char full_name[UVC_OPTIONS_MAX_LEN];
    char help[UVC_OPTIONS_HELP_MAX_LEN];
    void (*set_option)(void *thiz, char *option_param);
}uvc_demo_options;

typedef struct uvc_demo_config
{
    int vipp_dev;
    int uvc_dev;
    int bitrate; //unit:Mbps
    int dual_stream;
    int dual_stream_vipp_dev;
    int uvc_bulk_mode;
    int uac_in; //in host perspective. so uac_in means audio output in device, device should capture audio by mic.
    int uac_out;//in host perspective. so uac_out means audio input in device, device should play data by speaker.
    int uac_sample_rate;
    int uac_channel;
    int uac_bitwidth;
    int uac_aec;
    int uac_agc;
    int uac_ans;
    int debug;
}uvc_demo_config;

int parser_cmdline_param(int argc, char *argv[], uvc_demo_config *config, uvc_demo_config *dual_config);

#ifdef __cplusplus
}
#endif

#endif
