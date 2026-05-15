/******************************************************************************
  Copyright (C), 2001-2017, Allwinner Tech. Co., Ltd.
 ******************************************************************************
  File Name     : sample_takePicture.c
  Version       : Initial Draft
  Author        : Allwinner BU3-PD2 Team
  Created       : 2017/1/5
  Last Modified :
  Description   : mpp component implement
  Function List :
  History       :
******************************************************************************/

#include <endian.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zbar.h>

#include <utils/plat_log.h>
#include "media/mpi_sys.h"
#include "media/mm_comm_vi.h"
#include "media/mpi_vi.h"
#include "media/mpi_isp.h"
#include <SystemBase.h>
#include <mpi_videoformat_conversion.h>
#include <utils/VIDEO_FRAME_INFO_S.h>
#include <confparser.h>
#include "sample_identifyQRCode.h"
#include "sample_identifyQRCode_config.h"

#define ISP_RUN 1

static SampleIdentifyQRCodeContext *gSampleIdentifyQRCodeContext = NULL;

static void handle_exit()
{
    alogd("user want to exit!");
    if(NULL != gSampleIdentifyQRCodeContext)
    {
        gSampleIdentifyQRCodeContext->privCap.mThExitFlag = 1;
    }
}


static int hal_virvi_start(VI_DEV ViDev, VI_CHN ViCh, void *pAttr)
{
    int ret = -1;

    ret = AW_MPI_VI_CreateVirChn(ViDev, ViCh, pAttr);
    if (ret < 0)
    {
        aloge("Create VI Chn failed,VIDev = %d, VIChn = %d", ViDev, ViCh);
        return ret;
    }
    ret = AW_MPI_VI_SetVirChnAttr(ViDev, ViCh, pAttr);
    if (ret < 0)
    {
        aloge("Set VI ChnAttr failed,VIDev = %d,VIChn = %d", ViDev, ViCh);
        return ret;
    }
    ret = AW_MPI_VI_EnableVirChn(ViDev, ViCh);
    if (ret < 0)
    {
        aloge("VI Enable VirChn failed,VIDev = %d, VIChn = %d", ViDev, ViCh);
        return ret;
    }

    return 0;
}

static int hal_virvi_end(VI_DEV ViDev, VI_CHN ViCh)
{
    int ret = -1;
    ret = AW_MPI_VI_DisableVirChn(ViDev, ViCh);
    if (ret < 0)
    {
        aloge("Disable VI Chn failed,VIDev = %d, VIChn = %d", ViDev, ViCh);
        return ret;
    }
    ret = AW_MPI_VI_DestroyVirChn(ViDev, ViCh);
    if (ret < 0)
    {
        aloge("Destory VI Chn failed,VIDev = %d, VIChn = %d", ViDev, ViCh);
        return ret;
    }
    return 0;
}

static int ParseCmdLine(int argc, char **argv, SampleIdentifyQRCodeCmdLineParam *pCmdLinePara)
{
    alogd("sample identifyQRCode path:[%s], arg number is [%d]", argv[0], argc);
    int ret = 0;
    int i = 1;
    memset(pCmdLinePara, 0, sizeof(SampleIdentifyQRCodeCmdLineParam));
    while (i < argc)
    {
        if (!strcmp(argv[i], "-path"))
        {
            if (++i >= argc)
            {
                aloge("fatal error! use -h to learn how to set parameter!!!");
                ret = -1;
                break;
            }
            if (strlen(argv[i]) >= MAX_FILE_PATH_SIZE)
            {
                aloge("fatal error! file path[%s] too long: [%d]>=[%d]!", argv[i], strlen(argv[i]), MAX_FILE_PATH_SIZE);
            }
            strncpy(pCmdLinePara->mConfigFilePath, argv[i], MAX_FILE_PATH_SIZE - 1);
            pCmdLinePara->mConfigFilePath[MAX_FILE_PATH_SIZE-1] = '\0';
        }
        else if (!strcmp(argv[i], "-h"))
        {
            alogd("CmdLine param:\n"
                "\t-path /home/sample_takePicture.conf\n");
            ret = 1;
            break;
        }
        else
        {
            alogd("ignore invalid CmdLine param:[%s], type -h to get how to set parameter!", argv[i]);
        }
        i++;
    }
    return ret;
}

static void judgeCaptureFormat(char *pFormatConf, PIXEL_FORMAT_E *pcapFormat)
{
    if (NULL != pFormatConf)
    {
        if (!strcmp(pFormatConf, "nv21"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        }
        else if (!strcmp(pFormatConf, "yv12"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
        }
        else if (!strcmp(pFormatConf, "nv12"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
        }
        else if (!strcmp(pFormatConf, "yu12"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
        }
        /* aw compression format */
        else if (!strcmp(pFormatConf, "aw_afbc"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_AW_AFBC;
        }
        else if (!strcmp(pFormatConf, "aw_lbc_2_0x"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_0X;
        }
        else if (!strcmp(pFormatConf, "aw_lbc_2_5x"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_5X;
        }
        else if (!strcmp(pFormatConf, "aw_lbc_1_5x"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_5X;
        }
        else if (!strcmp(pFormatConf, "aw_lbc_1_0x"))
        {
            *pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_0X;
        }
        else
        {
            aloge("fatal error! wrong src pixfmt:%s", pFormatConf);
            alogw("use the default pixfmt %d", *pcapFormat);
        }
    }
}

static ERRORTYPE loadConfigPara(SampleIdentifyQRCodeConfig *pConfig, const char *conf_path)
{
    int ret = 0;
    char *ptr = NULL;

    if (NULL == pConfig)
    {
        aloge("fatal error! param is null");
        return FAILURE;
    }

    memset(pConfig, 0, sizeof(SampleIdentifyQRCodeConfig));
    pConfig->DevNum = 0;
    pConfig->FrameRate = 60;
    pConfig->SrcWidth = 1920;
    pConfig->SrcHeight = 1080;
    pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
    strcpy(pConfig->mStoreDirectory, "/mnt/extsd");
    pConfig->mViDropFrmCnt = 0;

    if (conf_path != NULL)
    {
        CONFPARSER_S stConfParser;
        ret = createConfParser(conf_path, &stConfParser);
        if(ret < 0)
        {
            aloge("load conf fail");
            return FAILURE;
        }
        pConfig->DevNum = GetConfParaInt(&stConfParser, CFG_Dev_Num, 0);
        pConfig->FrameRate = GetConfParaInt(&stConfParser, CFG_Frame_Rate, 0);
        pConfig->SrcWidth = GetConfParaInt(&stConfParser, CFG_Src_Width, 0);
        pConfig->SrcHeight = GetConfParaInt(&stConfParser, CFG_Src_Height, 0);
        ptr = (char*)GetConfParaString(&stConfParser, CFG_Src_Format, NULL);
        judgeCaptureFormat(ptr, &pConfig->SrcFormat);

        ptr = (char *)GetConfParaString(&stConfParser, CFG_COLOR_SPACE, NULL);
        if (ptr != NULL)
        {
            if (!strcmp(ptr, "jpeg"))
            {
                pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
            }
            else if (!strcmp(ptr, "rec709"))
            {
                pConfig->mColorSpace = V4L2_COLORSPACE_REC709;
            }
            else if (!strcmp(ptr, "rec709_part_range"))
            {
                pConfig->mColorSpace = V4L2_COLORSPACE_REC709_PART_RANGE;
            }
            else
            {
                aloge("fatal error! wrong color space:%s", ptr);
                pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
            }
        }

        alogd("srcPixFmt=%d, ColorSpace=%d", pConfig->SrcFormat, pConfig->mColorSpace);

        pConfig->mViDropFrmCnt = GetConfParaInt(&stConfParser, CFG_ViDropFrmCnt, 0);
        alogd("ViDropFrameNum: %d", pConfig->mViDropFrmCnt);

        ptr = (char*)GetConfParaString(&stConfParser, CFG_StoreDir, NULL);
        if (ptr)
        {
            strcpy(pConfig->mStoreDirectory, ptr);
        }

        alogd("dev_num=%d, src_width=%d, src_height=%d, frame_rate=%d, storDir=[%s]",
           pConfig->DevNum, pConfig->SrcWidth, pConfig->SrcHeight, pConfig->FrameRate,
           pConfig->mStoreDirectory);

        pConfig->mEncppEnable = GetConfParaInt(&stConfParser, CFG_EncppEnable, 0);
        pConfig->mTestDuration = GetConfParaUInt(&stConfParser, CFG_TEST_DURATION, 0);
        alogd("mEncppEnable[%d], test duration[%d]", pConfig->mEncppEnable, pConfig->mTestDuration);

        destroyConfParser(&stConfParser);
    }

    return SUCCESS;
}

static char *GetWifiSubstring(char *pStartPoint, char *pEndPoint)
{
    char *pTmp = NULL;
    char *pSubstringEnd = NULL;

    if ((NULL == pStartPoint) || (NULL == pEndPoint) || (pStartPoint >= pEndPoint))
    {
        aloge("fatal error! invali param");
        return NULL;
    }

    pTmp = pStartPoint;
    while (pTmp <= pEndPoint)
    {
        pSubstringEnd = strstr(pTmp, ";");
        if (NULL != pSubstringEnd)
        {
            // if substring include ';'
            if (*(pSubstringEnd - 1) != '\\')
            {
                alogd("find the end of substring");
                break;
            }
            else
            {
                pTmp = pSubstringEnd + 1;
                pSubstringEnd = NULL;
            }
        }
        else
        {
            aloge("fatal error! can not find the end of substring");
            break;
        }
    }

    if (NULL == pSubstringEnd)
    {
        return NULL;
    }

    // for example, substring is "S:MyNetworkSSID", we need "MyNetworkSSID"
    int pSubStrLen = pSubstringEnd - pStartPoint - 2;
    char *pSubStr = malloc(pSubStrLen + 1); // add '\0'
    if (NULL == pSubStr)
    {
        aloge("fatal error! malloc fail");
        return NULL;
    }
    memset(pSubStr, 0, pSubStrLen);

    strncpy(pSubStr, pStartPoint + 2, pSubStrLen);
    pSubStr[pSubStrLen] = '\0';

    return pSubStr;
}

static void *ExtractWifiInfo(const char *QRData)
{
    char pWifiLinkCmd[256];
    char *ssid = NULL;
    char *password = NULL;
    char *ssidStartPoint = NULL;
    char *passwordStartPoint = NULL;
    char *pQRDataENd = NULL;

    pQRDataENd = QRData + strlen(QRData);
    ssidStartPoint = strstr(QRData, "S:");
    ssid = GetWifiSubstring(ssidStartPoint, pQRDataENd);

    passwordStartPoint = strstr(QRData, "P:");
    password = GetWifiSubstring(passwordStartPoint, pQRDataENd);

    if ((NULL == ssid) || (NULL == password))
    {
        aloge("fatal error! can not find ssid or password");
        goto _out;
    }

    alogd("wifi ssid[%s], password[%s]", ssid, password);

    sprintf(pWifiLinkCmd, "wifi -c %s %s", ssid, password);
    alogd("execute wifi cmd: %s", pWifiLinkCmd);
    system(pWifiLinkCmd);

_out:
    if (NULL != ssid)
    {
        free(ssid);
    }
    if (NULL != password)
    {
        free(password);
    }

    return NULL;
}

static void *GetCSIFrameThread(void *pArg)
{
    uint64_t pStartTime = 0;    // unit: ms
    uint64_t pTestDuration = 0; // unit: ms
    VI_DEV ViDev;
    VI_CHN ViCh;
    int ret = 0;
    int ImgScanret = 0;

    IdentifyQRCode_Cap_S *pCap = (IdentifyQRCode_Cap_S *)pArg;
    SampleIdentifyQRCodeContext *pContext = (SampleIdentifyQRCodeContext*)pCap->mpContext;
    ViDev = pCap->Dev;
    ViCh = pCap->Chn;
    alogd("Cap threadid=0x%lx, ViDev = %d, ViCh = %d", pCap->thid, ViDev, ViCh);

    zbar_image_scanner_t *scanner = zbar_image_scanner_create();
    if (!scanner)
    {
        aloge("fatal error! create zbar image scanner fail!");
        return NULL;
    }

    if(zbar_image_scanner_set_config(scanner, ZBAR_QRCODE, ZBAR_CFG_ENABLE, 1) != 0)
    {
        aloge("fatal error! zbar_image_scanner_set_config failed\n");
        return NULL;
    }

    pStartTime = CDX_GetSysTimeUsMonotonic() / 1000;
    pTestDuration = pContext->mConfigPara.mTestDuration * 1000;
    while (!pCap->mThExitFlag)
    {
        if ((CDX_GetSysTimeUsMonotonic() / 1000 - pStartTime) >= pTestDuration)
        {
            aloge("scanner QRCode fail! scan timeout");
            break;
        }

        // vi get frame
        if ((ret = AW_MPI_VI_GetFrame(ViDev, ViCh, &pCap->pstFrameInfo, pCap->s32MilliSec)) != 0)
        {
            continue;
        }

        zbar_image_t *image = zbar_image_create();
        if(NULL == image)
        {
            aloge("fatal error! zbar_image_create failed");
            continue;
        }
        if (NULL == pCap->pstFrameInfo.VFrame.mpVirAddr[0])
        {
            aloge("mpVirAddr[0] is null");
            continue;
        }
        unsigned int pWidth = pCap->pstFrameInfo.VFrame.mWidth;
        unsigned int pHeight = pCap->pstFrameInfo.VFrame.mHeight;
        alogd("viraddr[%p] width[%d], height[%d]", pCap->pstFrameInfo.VFrame.mpVirAddr[0], pWidth, pHeight);
        zbar_image_set_format(image, *(unsigned long *)"Y800");
        zbar_image_set_size(image, pWidth, pHeight);
        zbar_image_set_data(image, (const void *)pCap->pstFrameInfo.VFrame.mpVirAddr[0], pWidth * pHeight, NULL);

        /* scan the image for barcodes */
        zbar_scan_image(scanner, image);
        for(zbar_symbol_t* symbol = zbar_image_first_symbol(image); symbol; symbol = zbar_symbol_next(symbol)) {
            /* do something useful with results */
            zbar_symbol_type_t type = zbar_symbol_get_type(symbol);
            const char *data = zbar_symbol_get_data(symbol);

            alogd("decoded %s symbol \"%s\"\n", zbar_get_symbol_name(type), data);
            if (strstr(data, "WIFI") != NULL)
            {
                alogd("find WIFI QR code");
                ExtractWifiInfo(data);
            }
            else
            {
                // todo
            }

            ImgScanret = 1;
        }

        /* clean up */
        zbar_image_destroy(image);
        // vi release frame
        AW_MPI_VI_ReleaseFrame(ViDev, ViCh, &pCap->pstFrameInfo);

        if (1 == ImgScanret)
        {
            break;
        }

        usleep(100000);
    }

    zbar_image_scanner_destroy(scanner);

    if (!ImgScanret)
    {
        aloge("get Frame fail or scanner QRCode fail!");
    }

    return NULL;
}

int main(int argc, char *argv[])
{
    int ret = 0;
	int result = 0;
    int vipp_dev = 0;
	int virvi_chn = 0;

    printf("Sample takePicture buile time = %s, %s.\r\n", __DATE__, __TIME__);
    SampleIdentifyQRCodeContext *pContext = (SampleIdentifyQRCodeContext*)malloc(sizeof(SampleIdentifyQRCodeContext));
    if (NULL == pContext)
    {
        aloge("fatal error, malloc failed! size %d", sizeof(SampleIdentifyQRCodeContext));
        result = -1;
        goto _exit;
    }
    memset(pContext, 0, sizeof(SampleIdentifyQRCodeContext));
    gSampleIdentifyQRCodeContext = pContext;

    if (signal(SIGINT, handle_exit) == SIG_ERR)
    {
        aloge("fatal error! can't catch SIGSEGV");
    }

    char *pConfigFilePath;
    if (argc > 1)
    {
        if(ParseCmdLine(argc, argv, &pContext->mCmdLinePara) != 0)
        {
            aloge("fatal error! command line param is wrong, exit!");
            result = -1;
            goto _exit;
        }

        if(strlen(pContext->mCmdLinePara.mConfigFilePath) > 0)
        {
            pConfigFilePath = pContext->mCmdLinePara.mConfigFilePath;
        }
        else
        {
            pConfigFilePath = DEFAULT_SAMPLE_VIRVI_CONF_PATH;
        }
    }
    else
    {
        pConfigFilePath = NULL;
    }
    /* parse config file. */
    if(loadConfigPara(&pContext->mConfigPara, pConfigFilePath) != SUCCESS)
    {
        aloge("fatal error! no config file or parse conf file fail");
        result = -1;
        goto _exit;
    }
    vipp_dev = pContext->mConfigPara.DevNum;

    alogd("======================================.\n");
    system("cat /proc/meminfo | grep Committed_AS");
    alogd("======================================.\n");
    /* start mpp systerm */
    MPP_SYS_CONF_S mSysConf;
    memset(&mSysConf, 0, sizeof(MPP_SYS_CONF_S));
    mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&mSysConf);
    ret = AW_MPI_SYS_Init();
    if (ret < 0)
    {
        aloge("sys Init failed!");
        result = -1;
        goto _exit;
    }

    VI_ATTR_S stAttr;
    /*Set VI Channel Attribute*/
    memset(&stAttr, 0, sizeof(VI_ATTR_S));
    stAttr.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    stAttr.memtype = V4L2_MEMORY_MMAP;
    stAttr.format.pixelformat = map_PIXEL_FORMAT_E_to_V4L2_PIX_FMT(pContext->mConfigPara.SrcFormat);
    stAttr.format.field = V4L2_FIELD_NONE;
    stAttr.format.colorspace = pContext->mConfigPara.mColorSpace;
    stAttr.format.width = pContext->mConfigPara.SrcWidth;
    stAttr.format.height = pContext->mConfigPara.SrcHeight;
    stAttr.nbufs = 5;
    stAttr.nplanes = 2;
    stAttr.fps = pContext->mConfigPara.FrameRate;
    /* update configuration anyway, do not use current configuration */
    stAttr.use_current_win = 0;
    stAttr.wdr_mode = 0;
    stAttr.capturemode = V4L2_MODE_VIDEO; /* V4L2_MODE_VIDEO; V4L2_MODE_IMAGE; V4L2_MODE_PREVIEW */
    stAttr.drop_frame_num = pContext->mConfigPara.mViDropFrmCnt; // drop 2 second video data, default=0
    AW_MPI_VI_CreateVipp(vipp_dev);
    AW_MPI_VI_SetVippAttr(vipp_dev, &stAttr);
#if ISP_RUN
    int iIspDev = 0;
    AW_MPI_ISP_Run(iIspDev);
#endif
    AW_MPI_VI_EnableVipp(vipp_dev);

    alogd("start init virvi cap");
    pContext->privCap.Dev = pContext->mConfigPara.DevNum;
    pContext->privCap.Chn = virvi_chn;
    pContext->privCap.s32MilliSec = 5000;
    pContext->privCap.mpContext = (void*)pContext;
    pContext->privCap.mThExitFlag = 0;
    ret = hal_virvi_start(vipp_dev, virvi_chn, NULL); /* For H264 */
    if(ret != 0)
    {
        aloge("virvi start failed!");
        result = -1;
        goto _destroy;
    }
    pContext->privCap.thid = 0;
    ret = pthread_create(&pContext->privCap.thid, NULL, GetCSIFrameThread, (void *)&pContext->privCap);
    if (ret < 0)
    {
        alogd("pthread_create failed, Dev[%d], Chn[%d].\n", pContext->privCap.Dev, pContext->privCap.Chn);
    }
    else
    {
        alogd("vipp[%d]virChn[%d]: get csi frame thread id=[0x%lx]", vipp_dev, virvi_chn, pContext->privCap.thid);
    }

    pthread_join(pContext->privCap.thid, NULL);

    ret = hal_virvi_end(vipp_dev, virvi_chn);
    if (ret != 0)
    {
        aloge("virvi end failed!");
        result = -1;
    }

_destroy:
    AW_MPI_VI_DisableVipp(vipp_dev);
#if ISP_RUN
    AW_MPI_ISP_Stop(iIspDev);
#endif
    AW_MPI_VI_DestroyVipp(vipp_dev);
    /* exit mpp systerm */
    ret = AW_MPI_SYS_Exit();
    if (ret < 0)
    {
        aloge("sys exit failed!");
        result = -1;
    }

_exit:
    if (pContext)
    {
        free(pContext);
    }
    alogd("%s test result: %s", argv[0], ((0 == result) ? "success" : "fail"));
    return result;
}
