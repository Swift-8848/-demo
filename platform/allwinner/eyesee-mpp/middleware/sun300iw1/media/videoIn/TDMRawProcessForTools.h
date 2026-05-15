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
#ifndef __TDMRAWPROCESSFORTOOLS_H__
#define __TDMRAWPROCESSFORTOOLS_H__

#include "tmessage.h"
#include "ComponentCommon.h"

#ifdef __cplusplus
       extern "C" {
#endif

#define TDM_RAW_PROCESS_FILE_PATH_MAX_LEN  (100)
#define MAX_LEN 301

typedef enum tdm_raw_process_type {
    TDM_RAW_DUMP_8BIT,
    TDM_RAW_DUMP_10BIT,
    TDM_RAW_DUMP_8BIT_FOR_TOOLS,
    TDM_RAW_DUMP_10BIT_FOR_TOOLS,
    TDM_RAW_PROCESS_LAST
} tdm_raw_process_type;

typedef struct tdm_raw_process_config_param {
    int mbus_code;
    int width;
    int height;
    char tdm_raw_file_path[TDM_RAW_PROCESS_FILE_PATH_MAX_LEN];
    char tdm_raw_flag_path[TDM_RAW_PROCESS_FILE_PATH_MAX_LEN];
    int frame_cnt_min;
    int frame_cnt_max;
} tdm_raw_process_config_param;

typedef struct RawInfo
{
    int isp_id;
    int width;
    int height;
    int fps;
    int wdr;
    char flagpath[MAX_LEN];
    char isp_cfg_path[MAX_LEN];
    char framepath[MAX_LEN];
    char fixedflagpath[MAX_LEN];
    tdm_raw_process_config_param tdm_raw_config_param;
    message_queue_t *pMsgQueue;
}RawInfo;

int tdm_raw_process_ft_open(int isp, tdm_raw_process_config_param *param);
int tdm_raw_process_ft_start(int isp, tdm_raw_process_config_param *param);
int tdm_raw_process_ft_stop(int isp);
int tdm_raw_process_ft_close(int isp);
static void *SaveTdmRawData(void *pThreadData);
static char *ReadFlagPath(char* flagpath);
pthread_t SendRawToApp(struct sensor_config *stConfig, int isp_id, message_queue_t* msg_que);

#ifdef __cplusplus
       }
#endif

#endif
