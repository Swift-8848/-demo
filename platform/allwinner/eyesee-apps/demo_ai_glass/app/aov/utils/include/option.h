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

#define OPTIONS_SHORT_NAME_MAX_LEN                  32
#define OPTIONS_FULL_NAME_MAX_LEN                   256
#define OPTIONS_HELP_MAX_LEN                        256
#define OPTIONS_FILE_PATH_MAX_LEN                   256

struct aov_demo_options
{
    char short_name[OPTIONS_SHORT_NAME_MAX_LEN];
    char full_name[OPTIONS_FULL_NAME_MAX_LEN];
    char help[OPTIONS_HELP_MAX_LEN];
    void (*set_option)(void *thiz, char *option_param);
};

#define MAX_FILE_PATH_SIZE (128)

struct aov_demo_config
{
    int suspend_ms;
    int encode_frame_cnt;
    int ms;
    int mst;
    int pdet;
    int camera_low_pw;
    int record_type;
    int frame_mode;
    int suspend_mode;
    int drop_frames;
    int attach_debug_osd;
    int ongoing_duration;
    int gyro_en;
    char aov_demo_file[MAX_FILE_PATH_SIZE];
    char aov_demo_subdirName[MAX_FILE_PATH_SIZE];
    char aov_demo_filePath[MAX_FILE_PATH_SIZE];
};

int  parser_cmdline_param(int argc, char *argv[], struct aov_demo_config *config);

#ifdef __cplusplus
}
#endif

#endif
