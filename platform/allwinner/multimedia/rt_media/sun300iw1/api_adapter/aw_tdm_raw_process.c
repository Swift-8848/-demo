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
// #include <utils/plat_log.h>
#include <string.h>
#include <sys/time.h>
#include "linux/media-bus-format.h"
// #include "tmessage.h"
// #include "media/mpi_isp.h"
// #include "ComponentCommon.h"
#include "awrt_log.h"
#include "aw_tdm_raw_process.h"

#define TDM_RAW_PROCESS_NUM_MAX       (4)
#define DUMP_DEV "/sys/class/sunxi_dump/dump"
#define TDM_RX_REG_BASE              (0x05908100)
#define TDMRAWFRAMECNTMIN 0
#define TDMRAWFRAMECNTMAX 1
#define TDMRAWFRAMETYPE 3
#define FIXEDCAPSPATH "raw"
#define FIXEDFRAMEPATH "/raw_frame"
#define FIXEDFLAGPATH "raw/raw_flag"
#define FIXEDWIDTHPATH "/raw_width"
#define FIXEDHEIGHTPATH "/raw_height"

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
    // message_queue_t *pMsgQueue;
}RawInfo;


typedef struct tdm_raw_process_context {
    int mIsp;
    tdm_raw_process_config_param config_param;
    int process_enable;
    int process_frame_cnt;
    FILE *tdm_raw_fp;
    unsigned char *tdm_buf;
    unsigned int tdm_buf_size;
    int mbus_code;
    char flagpath[TDM_RAW_PROCESS_FILE_PATH_MAX_LEN];
    int stop_process_flag;
} tdm_raw_process_context;

static tdm_raw_process_context gTdmRawProcessContext[TDM_RAW_PROCESS_NUM_MAX];
static int tdm_raw_process_ft_stop(int isp);

static char *ReadFlagPath(char* flagpath)
{
    char *buffer = NULL;

    FILE *file = fopen(flagpath, "r");
    if (file == NULL)
    {
        aw_loge("fatal error! open file[%s] fail! errno is %d", flagpath, errno);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    rewind(file);
    if (fileSize == 0)
    {
        aw_loge("fatal error! flag file is NULL!");
        goto exit;
    }
    buffer = (char *)malloc(sizeof(char) * (fileSize + 1));
    if (NULL == buffer)
    {
        aw_loge("fatal error! malloc fail! size is %ld", fileSize + 1);
        goto exit;
    }
    fread(buffer, sizeof(char), fileSize, file);
    buffer[fileSize] = '\0';

exit:
    fclose(file);

    return buffer;
}

static int DeleteFiles(char *filename)
{
    if(remove(filename) == 0)
    {
        aw_logd("Delete the flag file successfull");
    }
    else
    {
        aw_loge("Failed to delete flag file");
        return -1;
    }
    return 0;
}

static struct tdm_raw_process_context *tdm_raw_process_get_context(int isp)
{
    if (isp >= TDM_RAW_PROCESS_NUM_MAX)
    {
        aw_loge("fatal error! invalid isp id %d >= %d\n", isp, TDM_RAW_PROCESS_NUM_MAX);
        return NULL;
    }
    return &gTdmRawProcessContext[isp];
}

static int tdm_get_raw_format(int isp_dev){

    int tdm_lbc_enable = 0;
    int raw_format_flag = -1;
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp_dev);
    if(tdm_lbc_enable)
    {
        switch (pContext->mbus_code)
        {
            case MEDIA_BUS_FMT_SBGGR8_1X8:
            case MEDIA_BUS_FMT_SGBRG8_1X8:
            case MEDIA_BUS_FMT_SGRBG8_1X8:
            case MEDIA_BUS_FMT_SRGGB8_1X8:
            {
                raw_format_flag = TDM_RAW_DUMP_8BIT;
                break;
            }
            case MEDIA_BUS_FMT_SBGGR10_1X10:
            case MEDIA_BUS_FMT_SGBRG10_1X10:
            case MEDIA_BUS_FMT_SGRBG10_1X10:
            case MEDIA_BUS_FMT_SRGGB10_1X10:
            {
                raw_format_flag = TDM_RAW_DUMP_10BIT;
                break;
            }
            default:
                aw_loge("fatal error! isp%d tdm raw process type %d is invalid!", isp_dev, pContext->mbus_code);
                break;
        }
    }
    else
    {
        switch (pContext->mbus_code)
        {
            case MEDIA_BUS_FMT_SBGGR8_1X8:
            case MEDIA_BUS_FMT_SGBRG8_1X8:
            case MEDIA_BUS_FMT_SGRBG8_1X8:
            case MEDIA_BUS_FMT_SRGGB8_1X8:
            {
                raw_format_flag = TDM_RAW_DUMP_8BIT_FOR_TOOLS;
                break;
            }
            case MEDIA_BUS_FMT_SBGGR10_1X10:
            case MEDIA_BUS_FMT_SGBRG10_1X10:
            case MEDIA_BUS_FMT_SGRBG10_1X10:
            case MEDIA_BUS_FMT_SRGGB10_1X10:
            {
                raw_format_flag = TDM_RAW_DUMP_10BIT_FOR_TOOLS;
                break;
            }
            default:
                aw_loge("fatal error! isp%d tdm raw process type %d is invalid!", isp_dev, pContext->mbus_code);
                break;
        }
    }
    return raw_format_flag;
}

void rt_tdm_raw_data_process_stop(int isp)
{
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp);
    pContext->stop_process_flag = 1;
}

static void tdm_raw_data_process_ft_callback(struct vin_isp_tdm_event_status *param)
{
    int ret = 0;
    struct vin_isp_tdm_event_status *status = (struct vin_isp_tdm_event_status *)param;
    if (NULL == status)
    {
        aw_loge("fatal error! status is NULL!");
        return;
    }
    int isp = status->dev_id;
    if (isp >= TDM_RAW_PROCESS_NUM_MAX)
    {
        aw_loge("fatal error! invalid isp id %d >= %d\n", isp, TDM_RAW_PROCESS_NUM_MAX);
        return;
    }
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp);
    if (pContext->process_enable)
    {
        if (!(0 == pContext->config_param.frame_cnt_min && 0 == pContext->config_param.frame_cnt_max))
        {
            if (pContext->config_param.frame_cnt_min > pContext->process_frame_cnt || pContext->process_frame_cnt >= pContext->config_param.frame_cnt_max)
            {
                goto exit;
            }
        }

        unsigned int tdm_buf_id = status->buf_id;
        unsigned int tdm_buf_size = status->buf_size;
        unsigned int tdm_frm_fill_len = status->fill_len;
        unsigned int tdm_frm_head_len = status->head_len;
        unsigned int width = pContext->config_param.width;
        unsigned int height = pContext->config_param.height;
        unsigned int tdm_type = tdm_get_raw_format(isp);
        aw_logd("Get tdm raw type [%d]",tdm_type);

        char hightfdstr[128],widthfdstr[128];
        FILE *height_fp = NULL;
        FILE *width_fp = NULL;
        snprintf(hightfdstr, 128, "%s/raw_height", pContext->config_param.tdm_raw_file_path);
        snprintf(widthfdstr, 128, "%s/raw_width", pContext->config_param.tdm_raw_file_path);
        height_fp = fopen(hightfdstr, "w");
        if (NULL == height_fp)
        {
            aw_loge("fatal error! open %s failed! errno is %d", hightfdstr, errno);
        }
        fprintf(height_fp, "%u", height);
        if (height_fp)
        {
            fclose(height_fp);
            height_fp = NULL;
        }
        width_fp = fopen(widthfdstr, "w");
        if (NULL == width_fp)
        {
            aw_loge("fatal error! open %s failed! errno is %d", widthfdstr, errno);
        }
        fprintf(width_fp, "%u", width);
        if (width_fp)
        {
            fclose(width_fp);
            width_fp = NULL;
        }

        switch (tdm_type)
        {
            case TDM_RAW_DUMP_8BIT:
            case TDM_RAW_DUMP_10BIT:
            {
                char fdstr[128];
                FILE *fp = NULL;
                snprintf(fdstr, 128, "%s/raw_frame", pContext->config_param.tdm_raw_file_path);
                fp = fopen(fdstr, "w");
                if (NULL == fp)
                {
                    aw_loge("fatal error! open %s failed! errno is %d", fdstr, errno);
                    break;
                }

                struct vin_isp_tdm_data data;
                memset(&data, 0, sizeof(struct vin_isp_tdm_data));
                data.buf = malloc(tdm_buf_size);
                if (data.buf == NULL)
                {
                    aw_loge("fatal error! isp%d malloc size is %d error!", isp, tdm_buf_size);
                    fclose(fp);
                    break;
                }
                memset(data.buf, 0, tdm_buf_size);
                data.buf_size = tdm_buf_size;
                data.req_buf_id = tdm_buf_id;
                AWVideoInput_GetTdmData(isp, &data);

                char *tdm_data = data.buf + tdm_frm_fill_len;
                int tdm_data_len = data.buf_size - tdm_frm_fill_len;

                fwrite(tdm_data, tdm_data_len, 1, fp);

                aw_logd("isp%d save tdm raw file success, tdm_buf id:%d size:%d, tdm_frm fill_len:%d head_len:%d",
                    isp, tdm_buf_id, tdm_buf_size, tdm_frm_fill_len, tdm_frm_head_len);

                if (data.buf)
                {
                    free(data.buf);
                    data.buf = NULL;
                    data.buf_size = 0;
                }
                if (fp)
                {
                    fclose(fp);
                    fp = NULL;
                }
                DeleteFiles(pContext->flagpath);
                tdm_raw_process_ft_stop(isp);
                break;
            }
            case TDM_RAW_DUMP_8BIT_FOR_TOOLS:
            {
                char fdstr[128];
                FILE *fp = NULL;
                snprintf(fdstr, 128, "%s/raw_frame", pContext->config_param.tdm_raw_file_path);
                fp = fopen(fdstr, "w");
                if (NULL == fp)
                {
                    aw_loge("fatal error! open %s failed! errno is %d", fdstr, errno);
                    break;
                }

                struct vin_isp_tdm_data data;
                memset(&data, 0, sizeof(struct vin_isp_tdm_data));
                data.buf = malloc(tdm_buf_size);
                if (data.buf == NULL)
                {
                    aw_loge("fatal error! isp%d malloc size is %d error!", isp, tdm_buf_size);
                    fclose(fp);
                    break;
                }
                memset(data.buf, 0, tdm_buf_size);
                data.buf_size = tdm_buf_size;
                data.req_buf_id = tdm_buf_id;
                AWVideoInput_GetTdmData(isp, &data);

                char *tdm_data = data.buf + tdm_frm_fill_len + tdm_frm_head_len;
                int tdm_data_len = width*height;

                fwrite(tdm_data, tdm_data_len, 1, fp);

                aw_logd("isp%d save tdm raw file success, tdm_buf id:%d size:%d, tdm_frm fill_len:%d head_len:%d",
                    isp, tdm_buf_id, tdm_buf_size, tdm_frm_fill_len, tdm_frm_head_len);

                if (data.buf)
                {
                    free(data.buf);
                    data.buf = NULL;
                    data.buf_size = 0;
                }
                if (fp)
                {
                    fclose(fp);
                    fp = NULL;
                }
                DeleteFiles(pContext->flagpath);
                tdm_raw_process_ft_stop(isp);
                break;
            }
            case TDM_RAW_DUMP_10BIT_FOR_TOOLS:
            {
                char fdstr[128];
                FILE *fp = NULL;
                snprintf(fdstr, 128, "%s/raw_frame", pContext->config_param.tdm_raw_file_path);
                fp = fopen(fdstr, "w");
                if (NULL == fp)
                {
                    aw_loge("fatal error! open %s failed! errno is %d", fdstr, errno);
                    break;
                }

                struct vin_isp_tdm_data data;
                memset(&data, 0, sizeof(struct vin_isp_tdm_data));
                data.buf = malloc(tdm_buf_size);
                if (data.buf == NULL)
                {
                    aw_loge("fatal error! isp%d malloc size is %d error!", isp, tdm_buf_size);
                    fclose(fp);
                    break;
                }
                memset(data.buf, 0, tdm_buf_size);
                data.buf_size = tdm_buf_size;
                data.req_buf_id = tdm_buf_id;
                AWVideoInput_GetTdmData(isp, &data);

                char *tdm_data = data.buf + tdm_frm_fill_len + tdm_frm_head_len;
                int tdm_data_len = data.buf_size - tdm_frm_fill_len - tdm_frm_head_len;

                int buf_size = width*height*2;
                unsigned short *buf = (unsigned short *)malloc(buf_size);
                if (buf == NULL)
                {
                    aw_loge("fatal error! isp%d malloc size is %d error!", isp, buf_size);
                    free(data.buf);
                    fclose(fp);
                    break;
                }
                memset(buf, 0, buf_size);

                int stride = (((width * 10) + 511) & ~511)/8;;
                for (int h = 0; h < height; h++)
                {
                    for (int w = 0; w < stride/5; w++)
                    {
                        unsigned short p0 = tdm_data[stride*h + w*5 + 0];
                        unsigned short p1 = tdm_data[stride*h + w*5 + 1];
                        unsigned short p2 = tdm_data[stride*h + w*5 + 2];
                        unsigned short p3 = tdm_data[stride*h + w*5 + 3];
                        unsigned short p4 = tdm_data[stride*h + w*5 + 4];
                        buf[width*h + w*4 + 0] = (p0 << 2) + (p4 >> 6);
                        buf[width*h + w*4 + 1] = (p1 << 2) + ((p4 & 0x3f) >> 4);
                        buf[width*h + w*4 + 2] = (p2 << 2) + ((p4 & 0xf) >> 2);
                        buf[width*h + w*4 + 3] = (p3 << 2) + (p4 & 0x3);
                    }
                }

                fwrite(buf, buf_size, 1, fp);

                aw_logv("isp%d save tdm raw file success, tdm_buf id:%d size:%d, tdm_frm fill_len:%d head_len:%d",
                    isp, tdm_buf_id, tdm_buf_size, tdm_frm_fill_len, tdm_frm_head_len);

                if (buf)
                {
                    free(buf);
                    buf = NULL;
                    buf_size = 0;
                }
                if (data.buf)
                {
                    free(data.buf);
                    data.buf = NULL;
                    data.buf_size = 0;
                }
                if (fp)
                {
                    fclose(fp);
                    fp = NULL;
                }
                DeleteFiles(pContext->flagpath);
                tdm_raw_process_ft_stop(isp);
                break;
            }
            default:
                aw_loge("fatal error! isp%d tdm raw process type %d is invalid!", isp, pContext->config_param.mbus_code);
                break;
        }
    }

exit:
    pContext->process_frame_cnt++;

    AWVideoInput_ReturnTdmBuf(isp, status);

    return;
}

static int tdm_raw_process_ft_open(int isp, tdm_raw_process_config_param *param)
{
    int ret = 0;
    if (isp >= TDM_RAW_PROCESS_NUM_MAX)
    {
        aw_loge("fatal error! invalid isp id %d >= %d\n", isp, TDM_RAW_PROCESS_NUM_MAX);
        return -1;
    }

    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp);
    memset(pContext, 0, sizeof(tdm_raw_process_context));
    pContext->mIsp = isp;
    memcpy(&pContext->config_param, param, sizeof(tdm_raw_process_config_param));
    pContext->mbus_code = pContext->config_param.mbus_code;
    strncpy(pContext->flagpath, pContext->config_param.tdm_raw_flag_path, sizeof(pContext->flagpath) - 1);

    aw_logd("isp%d open process tdm raw data, mbus_code:%d, path:%s, w:%d, h:%d, frame_cnt min:%d max:%d", isp,
        pContext->config_param.mbus_code, pContext->config_param.tdm_raw_file_path, pContext->config_param.width,
        pContext->config_param.height, pContext->config_param.frame_cnt_min, pContext->config_param.frame_cnt_max);

    ret |= AWVideoInput_RegisterTdmBufDoneCallback(isp, &tdm_raw_data_process_ft_callback);

    return ret;
}

static int tdm_raw_process_ft_start(int isp, tdm_raw_process_config_param *param)
{
    if (isp >= TDM_RAW_PROCESS_NUM_MAX)
    {
        aw_loge("fatal error! invalid isp id %d >= %d\n", isp, TDM_RAW_PROCESS_NUM_MAX);
        return -1;
    }
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp);
    strncpy(pContext->config_param.tdm_raw_file_path, param->tdm_raw_file_path, sizeof(pContext->config_param.tdm_raw_file_path) - 1);

    pContext->process_frame_cnt = 0;
    pContext->process_enable = 1;
    aw_logd("isp%d start process tdm raw data", isp);

    return 0;
}

static int tdm_raw_process_ft_stop(int isp)
{
    if (isp >= TDM_RAW_PROCESS_NUM_MAX)
    {
        aw_loge("fatal error! invalid isp id %d >= %d\n", isp, TDM_RAW_PROCESS_NUM_MAX);
        return -1;
    }
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp);

    pContext->process_enable = 0;

    aw_logd("isp%d stop process tdm raw data", isp);

    return 0;
}

static int tdm_raw_process_ft_close(int isp)
{
    int ret = 0;

    if (isp >= TDM_RAW_PROCESS_NUM_MAX)
    {
        aw_loge("fatal error! invalid isp id %d >= %d\n", isp, TDM_RAW_PROCESS_NUM_MAX);
        return -1;
    }
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp);

    aw_logd("isp%d close process tdm raw data", isp);

    ret |= AWVideoInput_RegisterTdmBufDoneCallback(isp, NULL);

    if (pContext->tdm_buf)
    {
        free(pContext->tdm_buf);
        pContext->tdm_buf = NULL;
        pContext->tdm_buf_size = 0;
    }

    if (pContext->tdm_raw_fp)
    {
        fclose(pContext->tdm_raw_fp);
        pContext->tdm_raw_fp = NULL;
    }

    return ret;
}



static void *SaveTdmRawDataThread(void *pThreadData)
{
    RawInfo *pRawInfo = (RawInfo*)pThreadData;
    // message_t stCmdMsg;
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(pRawInfo->isp_id);
    int ret = -1;
    int tdm_time = 0;
    aw_logd("pRawInfo->flagpath is %s\n",pRawInfo->flagpath);
    while(!pContext->stop_process_flag)
    {
    // PROCESS_MESSAGE:
        // if (get_message(pRawInfo->pMsgQueue, &stCmdMsg) == 0)
        // {
        //     if (Stop == stCmdMsg.command)
        //     {
        //         ret = tdm_raw_process_ft_close(pRawInfo->isp_id);
        //         break;
        //     }
        //     else
        //     {
        //         aw_loge("fatal error! unknown command:0x%x", stCmdMsg.command);
        //     }
        //     goto PROCESS_MESSAGE;
        // }
        if((access(pRawInfo->flagpath, F_OK) == 0) &&(!pContext->process_enable))
        {
            if(tdm_time == 0)
            {
                tdm_raw_process_ft_open(pRawInfo->isp_id, &pRawInfo->tdm_raw_config_param);
                tdm_time++;
            }
            aw_logd("start to cap raw!\n");
            char *Datapath = ReadFlagPath(pRawInfo->flagpath);
            if (NULL == Datapath)
            {
                aw_loge("fatal error! Datapath is NULL!");
                usleep(100*1000);
                continue;
            }
            Datapath[strcspn(Datapath, "\n")] = 0;
            if (strlen(Datapath)+1 <= MAX_LEN)
            {
                strncpy(pRawInfo->framepath, Datapath, sizeof(pRawInfo->framepath) - 1);
            }
            else
            {
                aw_loge("fatal error! Datapath size %d is too long!", strlen(Datapath)+1);
            }
            strncpy(pRawInfo->tdm_raw_config_param.tdm_raw_file_path, pRawInfo->framepath, sizeof(pRawInfo->tdm_raw_config_param.tdm_raw_file_path) - 1);

            ret = tdm_raw_process_ft_start(pRawInfo->isp_id, &pRawInfo->tdm_raw_config_param);
            if(ret == 0)
            {
                aw_logd("RAW data written to the file successfully");
            }
            else
            {
                aw_logd("RAW data written to the file failed");
            }
            if (Datapath)
            {
                free(Datapath);
                Datapath = NULL;
            }
            usleep(100*1000);
        }
        else
        {
            usleep(100*1000);
        }
    }
    if (pRawInfo)
    {
        free(pRawInfo);
    }
    tdm_raw_process_ft_close(pRawInfo->isp_id);
    return (void*)ret;
}

pthread_t rt_send_raw_to_app(struct sensor_config *stConfig, int isp_id)
{
    int result = -1;
    int tdm_lbc_enable = -1;
    pthread_t mkdirpathTrd = 0;

    RawInfo *pRawInfo = (RawInfo*)malloc(sizeof(RawInfo));
    if (pRawInfo == NULL)
    {
        aw_loge("fatal error! malloc pRawInfo failed! size=%d", sizeof(RawInfo));
        return mkdirpathTrd;
    }
    memset(pRawInfo, 0, sizeof(RawInfo));
    pRawInfo->isp_id = isp_id;
    pRawInfo->width = stConfig->width;
    pRawInfo->height = stConfig->height;
    pRawInfo->fps = stConfig->fps_fixed;
    pRawInfo->wdr = stConfig->wdr_mode;
    struct tdm_raw_process_context *pContext = tdm_raw_process_get_context(isp_id);
    pContext->mbus_code = stConfig->mbus_code;
    pContext->stop_process_flag = 0;

    strncpy(pRawInfo->fixedflagpath, FIXEDFLAGPATH, sizeof(pRawInfo->fixedflagpath) - 1);
    sprintf(pRawInfo->isp_cfg_path, "/tmp/isp%d_%d_%d_%d_%d/", isp_id, stConfig->width, stConfig->height,stConfig->fps_fixed,stConfig->wdr_mode);
    strncpy(pRawInfo->flagpath, pRawInfo->isp_cfg_path, sizeof(pRawInfo->flagpath) - 1);
    strcat(pRawInfo->flagpath, pRawInfo->fixedflagpath);
    strncpy(pRawInfo->tdm_raw_config_param.tdm_raw_flag_path, pRawInfo->flagpath, sizeof(pRawInfo->tdm_raw_config_param.tdm_raw_flag_path) - 1);

    pRawInfo->tdm_raw_config_param.width = pRawInfo->width;
    pRawInfo->tdm_raw_config_param.height = pRawInfo->height;
    pRawInfo->tdm_raw_config_param.frame_cnt_min = 0;
    pRawInfo->tdm_raw_config_param.frame_cnt_max = 1;
    pRawInfo->tdm_raw_config_param.mbus_code = stConfig->mbus_code;

    result = pthread_create(&mkdirpathTrd, NULL, SaveTdmRawDataThread, (void *)pRawInfo);
    if (result != 0)
    {
        aw_loge("fatal error! pthread create fail[%d]", result);
    }

    return mkdirpathTrd;
}

// pthread_t SendRawToApp(struct sensor_config *stConfig, int isp_id, message_queue_t* msg_que)
// {
//     int result = -1;
//     int tdm_lbc_enable = -1;
//     pthread_t mkdirpathTrd = 0;

//     RawInfo *pRawInfo = (RawInfo*)malloc(sizeof(RawInfo));
//     if (pRawInfo == NULL)
//     {
//         aw_loge("fatal error! malloc pRawInfo failed! size=%d", sizeof(RawInfo));
//         return mkdirpathTrd;
//     }
//     memset(pRawInfo, 0, sizeof(RawInfo));
//     pRawInfo->isp_id = isp_id;
//     pRawInfo->width = stConfig->width;
//     pRawInfo->height = stConfig->height;
//     pRawInfo->fps = stConfig->fps_fixed;
//     pRawInfo->wdr = stConfig->wdr_mode;

//     strncpy(pRawInfo->fixedflagpath, FIXEDFLAGPATH, sizeof(pRawInfo->fixedflagpath) - 1);
//     sprintf(pRawInfo->isp_cfg_path, "/tmp/isp%d_%d_%d_%d_%d/", isp_id, stConfig->width, stConfig->height,stConfig->fps_fixed,stConfig->wdr_mode);
//     strncpy(pRawInfo->flagpath, pRawInfo->isp_cfg_path, sizeof(pRawInfo->flagpath) - 1);
//     strcat(pRawInfo->flagpath, pRawInfo->fixedflagpath);
//     strncpy(pRawInfo->tdm_raw_config_param.tdm_raw_flag_path, pRawInfo->flagpath, sizeof(pRawInfo->tdm_raw_config_param.tdm_raw_flag_path) - 1);

//     pRawInfo->tdm_raw_config_param.width = pRawInfo->width;
//     pRawInfo->tdm_raw_config_param.height = pRawInfo->height;
//     pRawInfo->tdm_raw_config_param.frame_cnt_min = 0;
//     pRawInfo->tdm_raw_config_param.frame_cnt_max = 1;
//     pRawInfo->tdm_raw_config_param.mbus_code = stConfig->mbus_code;
//     pRawInfo->pMsgQueue = msg_que;

//     result = pthread_create(&mkdirpathTrd, NULL, SaveTdmRawDataThread, (void *)pRawInfo);
//     if (result != 0)
//     {
//         aw_loge("fatal error! pthread create fail[%d]", result);
//     }

//     return mkdirpathTrd;
// }