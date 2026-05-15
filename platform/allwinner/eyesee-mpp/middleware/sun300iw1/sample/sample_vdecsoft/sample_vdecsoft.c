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

// #define LOG_NDEBUG 0
#define LOG_TAG "sample_vdecsoft"
#include "sample_vdecsoft.h"

#include "sample_vdecsoft_config.h"

static ERRORTYPE SampleVDecSoftCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event,
                                               void *pEventData)
{
    ERRORTYPE ret = SUCCESS;
    SampleVDecSoftContext *pContext = (SampleVDecSoftContext *)cookie;
    if (MOD_ID_VDECSOFT == pChn->mModId) {
        if (pChn->mChnId != pContext->mVDecSoftChn) {
            aloge("fatal error! VDec Soft chnId[%d]!=[%d]", pChn->mChnId, pContext->mVDecSoftChn);
        }
        switch (event) {
        case MPP_EVENT_NOTIFY_EOF: {
            alogd("VDec Soft channel notify APP that decode complete!");
            break;
        }
        default: {
            aloge("fatal error! unknown event[0x%x] from channel[0x%x][0x%x][0x%x]!", event,
                  pChn->mModId, pChn->mDevId, pChn->mChnId);
            ret = ERR_VDECSOFT_ILLEGAL_PARAM;
            break;
        }
        }
    } else {
        aloge("fatal error! why modId[0x%x]?!", pChn->mModId);
        ret = FAILURE;
    }
    return ret;
}

static int ParseCmdLine(int argc, char **argv, SampleVDecSoftCmdLineParam *pCmdLinePara)
{
    alogd("sample VDec Soft path:[%s], arg number is [%d]", argv[0], argc);
    int ret = 0;
    int i = 1;
    memset(pCmdLinePara, 0, sizeof(SampleVDecSoftCmdLineParam));
    while (i < argc) {
        if (!strcmp(argv[i], "-path")) {
            if (++i >= argc) {
                aloge("fatal error! use -h to learn how to set parameter!!!");
                ret = -1;
                break;
            }
            if (strlen(argv[i]) >= MAX_FILE_PATH_SIZE) {
                aloge("fatal error! file path[%s] too long: [%d]>=[%d]!", argv[i], strlen(argv[i]),
                      MAX_FILE_PATH_SIZE);
            }
            strncpy(pCmdLinePara->mConfigFilePath, argv[i], MAX_FILE_PATH_SIZE - 1);
            pCmdLinePara->mConfigFilePath[MAX_FILE_PATH_SIZE - 1] = '\0';
        } else if (!strcmp(argv[i], "-h")) {
            alogd(
                "CmdLine param:\n"
                "\t-path /home/sample_vdecsoft.conf\n");
            ret = 1;
            break;
        } else {
            alogd("ignore invalid CmdLine param:[%s], type -h to get how to set parameter!",
                  argv[i]);
        }
        i++;
    }
    return ret;
}

static ERRORTYPE loadSampleVDecSoftConfig(SampleVDecSoftConfig *pConfig, const char *conf_path)
{
    int ret = 0;
    char *ptr = NULL;
    CONFPARSER_S stConfParser;

    memset(&stConfParser, 0, sizeof(CONFPARSER_S));
    ret = createConfParser(conf_path, &stConfParser);
    if (ret != 0) {
        aloge("load conf fail!");
        return FAILURE;
    }

    memset(pConfig, 0, sizeof(SampleVDecSoftConfig));
    pConfig->mOutputPixelFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;

    ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_VDECSOFT_FORMAT, NULL);
    if (ptr != NULL) {
        if (strcmp(ptr, "h264") == 0) {
            // vbs file keep naked stream(sps+pps+idr+p). len file keep every stream size.
            ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_VDECSOFT_H264_VBS_PATH, NULL);
            if (ptr != NULL) strncpy(pConfig->mH264VbsPath, ptr, MAX_FILE_PATH_SIZE - 1);

            ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_VDECSOFT_H264_LEN_PATH, NULL);
            if (ptr != NULL) strncpy(pConfig->mH264LenPath, ptr, MAX_FILE_PATH_SIZE - 1);

            pConfig->mType = PT_H264;
        } else {
            aloge("fatal error! why not appoint vencoder type %s ?! exit program!", ptr);
            ret = FAILURE;
            goto exit;
        }
    }

    ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_VDECSOFT_DST_FILE_PATH, NULL);
    if (ptr != NULL) {
        strncpy(pConfig->mYuvFilePath, ptr, MAX_FILE_PATH_SIZE - 1);
    }

    ptr = (char *)GetConfParaString(&stConfParser, SAMPLE_VDECSOFT_OUTPUT_PIXEL_FORMAT, "");
    if (ptr != NULL) {
        if (!strcmp(ptr, "nv21")) {
            pConfig->mOutputPixelFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        } else if (!strcmp(ptr, "nv12")) {
            pConfig->mOutputPixelFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
        } else if (!strcmp(ptr, "yu12")) {
            pConfig->mOutputPixelFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
        } else if (!strcmp(ptr, "yv12")) {
            pConfig->mOutputPixelFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
        } else {
            aloge("fatal error! wrong video pixfmt:%s", ptr);
            alogw("use the default pixfmt %d", pConfig->mOutputPixelFormat);
        }
    }

    pConfig->mVideoWidth = GetConfParaInt(&stConfParser, SAMPLE_VDECSOFT_VIDEO_WIDTH, 1920);
    pConfig->mVideoHeight = GetConfParaInt(&stConfParser, SAMPLE_VDECSOFT_VIDEO_HEIGHT, 1080);
    pConfig->mVdecExtraFrameNum = GetConfParaInt(&stConfParser, SAMPLE_VDECSOFT_EXTRA_FRAME_NUM, 0);

exit:
    destroyConfParser(&stConfParser);

    return ret;
}

int main(int argc, char *argv[])
{
    int result = 0;
    alogd("Hello, sample_vdecsoft! func: decode h264 to yuv!");
    SampleVDecSoftContext stContext;

    // parse command line param
    if (ParseCmdLine(argc, argv, &stContext.mCmdLinePara) != 0) {
        // aloge("fatal error! command line param is wrong, exit!");
        result = -1;
        goto _exit;
    }
    char *pConfigFilePath;
    if (strlen(stContext.mCmdLinePara.mConfigFilePath) > 0) {
        pConfigFilePath = stContext.mCmdLinePara.mConfigFilePath;
    } else {
        pConfigFilePath = DEFAULT_SAMPLE_VDECSOFT_CONF_PATH;
    }

    // parse config file.
    if (loadSampleVDecSoftConfig(&stContext.mConfigPara, pConfigFilePath) != SUCCESS) {
        aloge("fatal error! no config file or parse conf file fail");
        result = -1;
        goto _exit;
    }

    // init mpp system
    memset(&stContext.mSysConf, 0, sizeof(MPP_SYS_CONF_S));
    stContext.mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&stContext.mSysConf);
    AW_MPI_SYS_Init();

    // config vdec chn attr.
    memset(&stContext.mVDecSoftAttr, 0, sizeof(stContext.mVDecSoftAttr));
    stContext.mVDecSoftAttr.mType = stContext.mConfigPara.mType;
    stContext.mVDecSoftAttr.mOutputPixelFormat = stContext.mConfigPara.mOutputPixelFormat;

    if (stContext.mConfigPara.mVdecExtraFrameNum >= 0) {
        stContext.mVDecSoftAttr.bEnableExtraFrameNum = TRUE;
        stContext.mVDecSoftAttr.mExtraFrameNum = stContext.mConfigPara.mVdecExtraFrameNum;
    }

    // create vdec soft channel.
    ERRORTYPE ret;
    BOOL bSuccessFlag = FALSE;
    stContext.mVDecSoftChn = 0;
    while (stContext.mVDecSoftChn < VDEC_MAX_CHN_NUM) {
        ret = AW_MPI_VDECSOFT_CreateChn(stContext.mVDecSoftChn, &stContext.mVDecSoftAttr);
        if (SUCCESS == ret) {
            bSuccessFlag = TRUE;
            alogd("create VDec soft channel[%d] success!", stContext.mVDecSoftChn);
            break;
        } else if (ERR_VDECSOFT_EXIST == ret) {
            alogd("VDec soft channel[%d] exist, find next!", stContext.mVDecSoftChn);
            stContext.mVDecSoftChn++;
        } else {
            aloge("create VDec channel[%d] fail! ret[0x%x]!", stContext.mVDecSoftChn, ret);
            break;
        }
    }
    if (FALSE == bSuccessFlag) {
        stContext.mVDecSoftChn = MM_INVALID_CHN;
        aloge("fatal error! create VDec channel fail!");
    }

    MPPCallbackInfo cbInfo;
    cbInfo.cookie = (void *)&stContext;
    cbInfo.callback = (MPPCallbackFuncType)&SampleVDecSoftCallbackWrapper;
    AW_MPI_VDECSOFT_RegisterCallback(stContext.mVDecSoftChn, &cbInfo);

    AW_MPI_VDECSOFT_StartRecvStream(stContext.mVDecSoftChn);

    char DstPath[128] = {0};
    VDECSOFT_STREAM_S nStreamInfo;
    int nMaxStreamSize = 1024 * 1024;
    VDECSOFT_FRAME_INFO_S nFrameInfo;
    memset(&nStreamInfo, 0, sizeof(nStreamInfo));
    nStreamInfo.pAddr = (unsigned char *)malloc(nMaxStreamSize);  // max size
    if (NULL == nStreamInfo.pAddr) {
        aloge("fatal error! malloc nStreamInfo.pAddr fail! size=4MB");
        goto _exit_1;
    }
    memset(nStreamInfo.pAddr, 0, nMaxStreamSize);

    int yuvId = 0;

    if (stContext.mVDecSoftAttr.mType == PT_H264) {
        alogd("-----------------------decode h264 naked stream begin-----------------------------");
        FILE *fp_bs = fopen(stContext.mConfigPara.mH264VbsPath, "rb");
        FILE *fp_sz = fopen(stContext.mConfigPara.mH264LenPath, "rb");
        if ((fp_bs == NULL) || (fp_sz == NULL)) {
            aloge("fopen fail! BitStreamFile: %p, %s, LenFile: %p, %s", fp_bs,
                  stContext.mConfigPara.mH264VbsPath, fp_sz, stContext.mConfigPara.mH264LenPath);
            goto _exit_1;
        }
        fseek(fp_sz, 0, SEEK_END);
        int nLenFileSize = ftell(fp_sz);
        fseek(fp_sz, 0, SEEK_SET);
        char *pLenStr = malloc(nLenFileSize);
        if (NULL == pLenStr) {
            aloge("fatal error! malloc pLenStr fail! size=%d", nLenFileSize);
            goto _exit_1;
        }
        memset(pLenStr, 0, nLenFileSize);
        fread(pLenStr, 1, nLenFileSize, fp_sz);
        char *endptr0 = pLenStr, *endptr1 = pLenStr + nLenFileSize;

        sprintf(DstPath, "%sh264.yuv", stContext.mConfigPara.mYuvFilePath);
        stContext.mFpDstFile = fopen(DstPath, "wb");
        if (stContext.mFpDstFile == NULL) {
            aloge("fatal error! Can't create file %s", DstPath);
            exit(-1);
        }

        while (1) {
            int pkt_sz;
            pkt_sz = strtol(endptr0, &endptr1, 10);
            endptr0 += 8;  // endptr1;
            if (pkt_sz) {
                alogd("yuvId=%d, pkt_sz=%d", yuvId, pkt_sz);
                int rd_cnt = fread(nStreamInfo.pAddr, 1, pkt_sz, fp_bs);
                if (rd_cnt == pkt_sz) {
                    nStreamInfo.mLen = rd_cnt;
                    alogd("read vbs packet rd_cnt=%d", rd_cnt);
                }
            } else {
                nStreamInfo.mLen = 0;
                alogw("pkt_sz = 0 or yuvId big enough, exit loop!");
            }

        __TryToSendStream:
            // send stream to soft vdec

            ret = AW_MPI_VDECSOFT_SendStream(stContext.mVDecSoftChn, &nStreamInfo, 100);
            if (ret != SUCCESS) {
                alogw("send stream fail. ret = %d", ret);
            }

            usleep(100);
        __TryToGetFrame:
            // get frame from soft vdec
            if ((ret = AW_MPI_VDECSOFT_GetImage(stContext.mVDecSoftChn, &nFrameInfo)) == SUCCESS) {
#define SAVE_YUV 0
#if SAVE_YUV
                sprintf(DstPath, "%s%02d_%d_%d.yuv", stContext.mConfigPara.mYuvFilePath, yuvId,
                        nFrameInfo.VFrame.mWidth, nFrameInfo.VFrame.mHeight);
                // open yuv file
                stContext.mFpDstFile = fopen(DstPath, "wb");
#endif
                if (nFrameInfo.VFrame.mPixelFormat == MM_PIXEL_FORMAT_YUV_PLANAR_420) {
                    uint8_t *y_plane = (uint8_t *)(uintptr_t)nFrameInfo.VFrame.mpVirAddr[0];
                    uint8_t *u_plane = (uint8_t *)(uintptr_t)nFrameInfo.VFrame.mpVirAddr[1];
                    uint8_t *v_plane = (uint8_t *)(uintptr_t)nFrameInfo.VFrame.mpVirAddr[2];
                    const int width = nFrameInfo.VFrame.mWidth;
                    const int height = nFrameInfo.VFrame.mHeight;
                    const int y_stride = nFrameInfo.VFrame.mStride[0];
                    const int u_stride = nFrameInfo.VFrame.mStride[1];
                    const int v_stride = nFrameInfo.VFrame.mStride[2];

                    for (int i = 0; i < height; i++) {
                        fwrite(y_plane, 1, width, stContext.mFpDstFile);
                        y_plane += y_stride;
                    }

                    for (int i = 0; i < height / 2; i++) {
                        fwrite(u_plane, 1, width / 2, stContext.mFpDstFile);
                        u_plane += u_stride;
                    }

                    for (int i = 0; i < height / 2; i++) {
                        fwrite(v_plane, 1, width / 2, stContext.mFpDstFile);
                        v_plane += v_stride;
                    }

                } else if (nFrameInfo.VFrame.mPixelFormat == MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
                    uint8_t *y_data = (uint8_t *)nFrameInfo.VFrame.mpVirAddr[0];
                    uint8_t *uv_data = (uint8_t *)nFrameInfo.VFrame.mpVirAddr[1];
                    int y_stride = nFrameInfo.VFrame.mStride[0];
                    int uv_stride = nFrameInfo.VFrame.mStride[1];
                    int width = nFrameInfo.VFrame.mWidth;
                    int height = nFrameInfo.VFrame.mHeight;

                    for (int i = 0; i < height; i++) {
                        fwrite(y_data, 1, width, stContext.mFpDstFile);
                        y_data += y_stride;
                    }

                    for (int i = 0; i < height / 2; i++) {
                        fwrite(uv_data, 1, width, stContext.mFpDstFile);
                        uv_data += uv_stride;
                    }
                }
#if SAVE_YUV
                fclose(stContext.mFpDstFile);
#endif
                AW_MPI_VDECSOFT_ReleaseImage(stContext.mVDecSoftChn, &nFrameInfo);
                alogd("--------------get one yuv frame(%s)-----------------", DstPath);
                yuvId++;
            }
            usleep(100);

            if (pkt_sz == 0) break;
        }
        free(pLenStr);
        if (stContext.mFpDstFile) fclose(stContext.mFpDstFile);
        alogd("-----------------------decode h264 naked stream end-----------------------------");
    }

_exit_1:
    if (nStreamInfo.pAddr) {
        free(nStreamInfo.pAddr);
    }

    // stop vdec channel.
    AW_MPI_VDECSOFT_StopRecvStream(stContext.mVDecSoftChn);
    AW_MPI_VDECSOFT_DestroyChn(stContext.mVDecSoftChn);

    // exit mpp system
    AW_MPI_SYS_Exit();

_exit:
    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    return result;
}
