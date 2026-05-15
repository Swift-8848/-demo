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
#include "cdx_config.h"
#include "vdecoder.h"
// #include "libcedarc.h"
#include "video_interface.h"
#include <stdio.h>
#include <string.h>
#include <sys/time.h>

typedef struct{
    VConfig             VideoConf;//初始化播放器参数，播放器配置以及视频信息
    VideoStreamInfo     VideoInfo;//视频流信息
    VideoDecoder       *pVideoDec;//播放器handle
}video_ctrl_t;

time_t GetNowUs(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);

    return (time_t)tv.tv_sec * 1000000ll + tv.tv_usec;
}

static int input_fmt_map(int format)
{
    int out = 0;
    switch(format)
    {
        case VIDEO_INPUT_FMT_H264:
            out = VIDEO_CODEC_FORMAT_H264;
            break;
        case VIDEO_INPUT_FMT_H265:
            out = VIDEO_CODEC_FORMAT_H265;
            break;
        case VIDEO_INPUT_FMT_MJPEG:
            out = VIDEO_CODEC_FORMAT_MJPEG;
            break;
        default:
            out = -1;
        break;
    }
    return out;
}

static int output_fmt_map(int format)
{
    int out = 0;
    switch(format)
    {
        case VIDEO_OUTPUT_FMT_YV12:
            out = PIXEL_FORMAT_YV12;
            break;
        case VIDEO_OUTPUT_FMT_NV21:
            out = PIXEL_FORMAT_NV21;
            break;
        default:
            out = -1;
        break;
    }
    return out;
}

static int get_output_format(int format)
{
    int out = 0;
    switch(format)
    {
        case PIXEL_FORMAT_YV12:
            out = VIDEO_OUTPUT_FMT_YV12;
            break;
        case PIXEL_FORMAT_NV21:
            out = VIDEO_OUTPUT_FMT_NV21;
            break;
        default:
            out = -1;
        break;
    }
    return out;
}

void* vdecoder_create(int in_fmt, int out_fmt, int buf_size)
{
    int ret = 0;
    int input_format = 0;
    int output_format = 0;
    video_ctrl_t *video_ctrl = NULL;

    input_format  = input_fmt_map(in_fmt);
    output_format = output_fmt_map(out_fmt);
    if(input_format < 0 || output_format < 0 || buf_size < 0)
    {
        printf("format err! in = %d out = %d\n",in_fmt, out_fmt);
        goto init_err;
    }

    video_ctrl = malloc(sizeof(video_ctrl_t));
    if(video_ctrl == NULL)
    {
        printf("malloc fail!\n");
        goto init_err;
    }
    memset(video_ctrl, 0, sizeof(video_ctrl_t));

    video_ctrl->pVideoDec = CreateVideoDecoder();
    if(video_ctrl->pVideoDec == NULL)
    {
        printf("video decoder open fail!");
        goto init_err;
    }

    video_ctrl->VideoInfo.eCodecFormat = input_format;
    video_ctrl->VideoConf.eOutputPixelFormat = output_format;//PIXEL_FORMAT_NV21;
    video_ctrl->VideoConf.nAlignStride = 32;
    video_ctrl->VideoConf.nDisplayHoldingFrameBufferNum = 0;
    video_ctrl->VideoConf.nDeInterlaceHoldingFrameBufferNum = 0;
    video_ctrl->VideoConf.nRotateHoldingFrameBufferNum = 0;
    video_ctrl->VideoConf.nVbvBufferSize = buf_size;
    if(video_ctrl->VideoInfo.eCodecFormat == VIDEO_CODEC_FORMAT_MJPEG)
    {
        video_ctrl->VideoConf.nDecodeSmoothFrameBufferNum = 0;
        video_ctrl->VideoConf.bThumbnailMode = 1;
    }
    else
    {
        video_ctrl->VideoConf.nDecodeSmoothFrameBufferNum = 3;
    }

    ret = InitializeVideoDecoder(video_ctrl->pVideoDec, &video_ctrl->VideoInfo ,&video_ctrl->VideoConf);
    if(ret < 0)
    {
        printf("video decoder init fail!");
        goto init_err;
    }
    return video_ctrl;

init_err:
    if(video_ctrl != NULL)
    {
        if(video_ctrl->pVideoDec != NULL)
        {
            DestroyVideoDecoder(video_ctrl->pVideoDec);
        }
        free(video_ctrl);
    }

    return NULL;
}

int vdecoder_check_frame_size(void *h_vdec, int size)
{
    int nValidSize;
    video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;

    if(video_ctrl == NULL)
    {
        return -1;
    }

    if(size > video_ctrl->VideoConf.nVbvBufferSize)
    {
        return -1;
    }
    return 1;
}

int vdecoder_submit_frame(void *h_vdec, unsigned char *buffer, int length, int is_start, int is_end)
{
    unsigned char *buf = NULL, *ringBuf = NULL;
    int buflen = 0, ringBufLen = 0;
    VideoStreamDataInfo  dataInfo = {0};
    int nValidSize = 0;
    video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;

    if(video_ctrl == NULL || buffer == NULL || length == 0)
    {
        printf("%s: parament error, video_ctrl[%p] buffer[%p] length[%d]\n", __FUNCTION__, video_ctrl, buffer, length);
        return -1;
    }

    nValidSize = VideoStreamBufferSize(video_ctrl->pVideoDec, 0) - VideoStreamDataSize(video_ctrl->pVideoDec, 0);
    if(nValidSize < length)
    {
        printf("sbm buffer overflow, nValidSize[%d] length[%d]\n", nValidSize, length);
        return -2;
    }

    if(RequestVideoStreamBuffer(video_ctrl->pVideoDec,
                                length,
                                (char**)&buf,
                                &buflen,
                                (char**)&ringBuf,
                                &ringBufLen,
                                0))
    {
        printf("Request Video Stream Buffer failed length = %d",length);
        return -2;
    }
    if(buflen + ringBufLen < length)
    {
        printf("#####Error: request buffer failed, buffer is not enough");
        goto req_err;
    }

    if(buflen >= length)
    {
        memcpy(buf, buffer, length);
    }
    else
    {
        memcpy(buf, buffer, buflen);
        memcpy(ringBuf, buffer + buflen, length - buflen);
    }

    memset(&dataInfo, 0, sizeof(VideoStreamDataInfo));
    dataInfo.pData   = buf;
    dataInfo.nLength = length;
    dataInfo.bIsFirstPart = is_start;
    dataInfo.bIsLastPart = is_end;
    dataInfo.bValid = 1;
    dataInfo.nPts = -1;

    if(SubmitVideoStreamData(video_ctrl->pVideoDec, &dataInfo, 0))
    {
        printf("sub err!");
        goto req_err;
    }

    return 0;

req_err:
    if(video_ctrl->pVideoDec != NULL)
    {
        DestroyVideoDecoder(video_ctrl->pVideoDec);
        video_ctrl->pVideoDec = NULL;
    }
    return -1;
}

int vdecoder_decode_frame(void *h_vdec)
{
    int endofstream = 0;
    int dropBFrameifdelay = 0;
    int64_t currenttimeus = 0;
    int decodekeyframeonly = 0;
    int ret = 0;
    video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;

    if(video_ctrl == NULL)
    {
        return -1;
    }

    ret = DecodeVideoStream(video_ctrl->pVideoDec, endofstream, decodekeyframeonly,
                        dropBFrameifdelay, currenttimeus);
    // printf("DecodeVideoStream ret = %d\n",ret);
    switch (ret)
    {
        case VDECODE_RESULT_KEYFRAME_DECODED:
        {
            ret = VIDEO_DEC_KEY_FRAME;
            break;
        }

        case VDECODE_RESULT_FRAME_DECODED:
        {
            ret = VIDEO_DEC_NORMAL_FRAME;
            break;
        }

        case VDECODE_RESULT_OK:
        case VDECODE_RESULT_CONTINUE:
        {
            ret = VIDEO_DEC_NO_ERROR;
            break;
        }

        case VDECODE_RESULT_NO_BITSTREAM:
        {
            ret = VIDEO_ERR_NO_BITSTREAM;
            break;
        }

        case VDECODE_RESULT_NO_FRAME_BUFFER:
        {
            ret = VIDEO_ERR_NO_FRAMEBUFFER;
            break;
        }

        case VDECODE_RESULT_RESOLUTION_CHANGE:
        {
            ResetVideoDecoder(video_ctrl->pVideoDec);
            ret = VIDEO_ERR_RESOLUTION_CHANGE;
            break;
        }

        case VDECODE_RESULT_UNSUPPORTED:
        default:
            printf("video decode Error: %d ", ret);
            ret = VIDEO_ERR_UNSUPPORT_FORMAT;
            break;
    }

    return ret;
}

int vdecoder_request_frame(void *h_vdec, video_frame_para_t *para)
{
    int ret = 0;
    VideoPicture *videoPicture = NULL;
    video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;

    if(video_ctrl == NULL)
    {
        return -1;
    }

    ret = ValidPictureNum(video_ctrl->pVideoDec, 0);
    if(ret == 0)
    {
        // memset(para,0,sizeof(video_frame_para_t));
        return -1;
    }

    videoPicture = RequestPicture(video_ctrl->pVideoDec, 0);
    if (videoPicture == NULL)
    {
        printf("RequestPicture fail\n");
        // memset(para,0,sizeof(video_frame_para_t));
        return -1;
    }

    para->format = get_output_format(videoPicture->ePixelFormat);
    para->width  = videoPicture->nWidth;
    para->height = videoPicture->nHeight;
    para->crop.x = videoPicture->nLeftOffset;
    para->crop.y = videoPicture->nTopOffset;
    para->crop.w = videoPicture->nRightOffset  - videoPicture->nLeftOffset;
    para->crop.h = videoPicture->nBottomOffset - videoPicture->nTopOffset;
    para->addr[0] = videoPicture->pData0;
    para->addr[1] = videoPicture->pData1;
    para->addr[2] = videoPicture->pData2;
    para->phy_addr[0] = CdcMemGetPhysicAddress(video_ctrl->VideoConf.memops,videoPicture->pData0);
    para->phy_addr[1] = CdcMemGetPhysicAddress(video_ctrl->VideoConf.memops,videoPicture->pData1);
    para->phy_addr[2] = CdcMemGetPhysicAddress(video_ctrl->VideoConf.memops,videoPicture->pData2);
    para->h_pic = videoPicture;
    para->fd = CdcGetBufferFd(video_ctrl->VideoConf.memops, para->addr[0]);
    return ret;
}

int vdecoder_destroy(void *h_vdec)
{
    video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;
    if(video_ctrl == NULL)
    {
        return -1;
    }

    DestroyVideoDecoder(video_ctrl->pVideoDec);
    free(video_ctrl);
    return 0;
}

int vdecoder_release_frame(void *h_vdec, video_frame_para_t *para)
{
    // VideoPicture *pPicture = NULL;
    // VideoDecoderContext *pVideoDecCtx = NULL;
    // Fbm*         pFbm = NULL;
    // video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;

    // if(video_ctrl == NULL)
    // {
    //     return -1;
    // }

    // pVideoDecCtx = (VideoDecoderContext *)video_ctrl->pVideoDec;

    // pFbm = pVideoDecCtx->pFbm[0];
    // if(pFbm == NULL)
    // {
    //     return -1;
    // }
    // pPicture = FbmIndexToPointer((u8)para->id, pFbm);

    // if (pPicture == NULL)
    // {
    //     return -1;
    // }
    video_ctrl_t *video_ctrl = (video_ctrl_t *)h_vdec;
    if (h_vdec == NULL || para == NULL || para->h_pic == NULL)
    {
        return -1;
    }

    ReturnPicture(video_ctrl->pVideoDec, para->h_pic);

    para->h_pic = NULL;
    return 0;
}

