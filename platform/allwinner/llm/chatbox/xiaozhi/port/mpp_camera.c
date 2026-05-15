/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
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

#include <utils/plat_log.h>
#include "media/mpi_sys.h"
#include "media/mm_comm_vi.h"
#include "media/mpi_vi.h"
#include "media/mpi_isp.h"
#include <mpi_venc.h>
#include <SystemBase.h>
#include <mpi_videoformat_conversion.h>
#include <utils/VIDEO_FRAME_INFO_S.h>
#include <confparser.h>
#include <plat_type.h>
#include <tsemaphore.h>
#include "mpp_camera.h"

#define MAX_FILE_PATH_SIZE  (256)
#define DEFAULT_JPG_NAME "01.jpg"

#define DEFAULT_SAMPLE_VIRVI_CONF_PATH  "/etc/sample_takePicture.conf"

#define CFG_Dev_Num            "dev_num"
#define CFG_Src_Width          "src_width"
#define CFG_Src_Height         "src_height"
#define CFG_Frame_Rate         "frame_rate"
#define CFG_Src_Format         "src_format"
#define CFG_Output_Format      "output_format"
#define CFG_COLOR_SPACE        "color_space"

#define CFG_ViDropFrmCnt         "drop_frm_num"

#define CFG_TakePictureMode      "take_picture_mode"
#define CFG_TakePictureInterval  "take_picture_interval"
#define CFG_TakePictureNum       "take_picture_num"
#define CFG_JpegWidth            "jpeg_width"
#define CFG_JpegHeight           "jpeg_height"
#define CFG_StoreDir             "store_dir"

#define CFG_ENCODE_ROTATE        "encode_rotate"
#define CFG_MIRROR               "mirror"

#define CFG_CROP_ENABLE          "crop_en"
#define CFG_CROP_RECT_X          "crop_rect_x"
#define CFG_CROP_RECT_Y          "crop_rect_y"
#define CFG_CROP_RECT_WIDTH      "crop_rect_w"
#define CFG_CROP_RECT_HEIGHT     "crop_rect_h"

#define CFG_THUMB_WIDTH         "thumb_width"
#define CFG_THUMB_HEIGHT        "thumb_height"
#define CFG_THUMB_QUALITY       "thumb_quality"
#define CFG_THUMB_SAVE_FLAG     "thumb_save_to_file_enable"

#define CFG_EncppEnable          "encpp_enable"
typedef struct TakePicture_Cap_S {
	pthread_t thid;
	VI_DEV Dev;
	VI_CHN Chn;
	int s32MilliSec;
	VIDEO_FRAME_INFO_S pstFrameInfo;
	void *mpContext;    //SampleTakePictureContext*

	int mRawStoreNum;
	int mJpegStoreNum;

	VENC_CHN mChn;
	VENC_CHN_ATTR_S mChnAttr;
	VENC_PARAM_JPEG_S mJpegParam;
	VENC_EXIFINFO_S mExifInfo;
	VENC_STREAM_S mOutStream;
	VENC_JPEG_THUMB_BUFFER_S mJpegThumbBuf;
	cdx_sem_t mSemFrameBack;
	unsigned int mCurFrameId;
	mpp_camera_pic *camera_pic_data;
} TakePicture_Cap_S;

typedef struct SampleTakePictureCmdLineParam {
	char mConfigFilePath[MAX_FILE_PATH_SIZE];
}SampleTakePictureCmdLineParam;

typedef struct SampleTakePictureConfig {
	int DevNum;
	int SrcWidth;
	int SrcHeight;
	int FrameRate;
	unsigned int SrcFormat;
	unsigned int OutputFormat;
	enum v4l2_colorspace mColorSpace;
	int mViDropFrmCnt;

	int mTakePictureMode;
	int mTakePictureNum;
	int mTakePictureInterval;
	int mJpegWidth;
	int mJpegHeight;
	char mStoreDirectory[MAX_FILE_PATH_SIZE];   //e.g.: /mnt/extsd

	int mEncodeRotate;
	int mHorizonFlipFlag;

	BOOL mCropEnable;
	int mCropRectX;
	int mCropRectY;
	int mCropRectWidth;
	int mCropRectHeight;

	unsigned int mThumbWidth;
	unsigned int mThumbHeight;
	int mThumbQuality;
	int mThumbSaveFlag;

	int mEncppEnable;
}SampleTakePictureConfig;

enum TAKE_PICTURE_MODE_E {
	TAKE_PICTURE_MODE_NULL = 0,
	TAKE_PICTURE_MODE_NORMAL,   // stream off -> stream on -> take picture -> stream off -> stream on
	TAKE_PICTURE_MODE_FAST,     // same as normal mode but do not need to stream off/on, use preview capture setting.
	TAKE_PICTURE_MODE_CONTINUOUS, //fast mode, take picture more times, need set PictureInterval(if 0, encode frame by frame), need set PictureNumber.
};

typedef struct SampleTakePictureContext {
	SampleTakePictureCmdLineParam mCmdLinePara;
	SampleTakePictureConfig mConfigPara;
	enum TAKE_PICTURE_MODE_E mTakePicMode;

	TakePicture_Cap_S privCap[MAX_VIPP_DEV_NUM][MAX_VIR_CHN_NUM];
}SampleTakePictureContext;

#define ISP_RUN 1

static int hal_virvi_start(VI_DEV ViDev, VI_CHN ViCh, void *pAttr)
{
	int ret = -1;

	ret = AW_MPI_VI_CreateVirChn(ViDev, ViCh, pAttr);
	if (ret < 0) {
		aloge("Create VI Chn failed,VIDev = %d,VIChn = %d", ViDev, ViCh);
		return ret;
	}
	ret = AW_MPI_VI_SetVirChnAttr(ViDev, ViCh, pAttr);
	if (ret < 0) {
		aloge("Set VI ChnAttr failed,VIDev = %d,VIChn = %d", ViDev, ViCh);
		return ret;
	}
	ret = AW_MPI_VI_EnableVirChn(ViDev, ViCh);
	if (ret < 0) {
		aloge("VI Enable VirChn failed,VIDev = %d,VIChn = %d", ViDev, ViCh);
		return ret;
	}

	return 0;
}

static int hal_virvi_end(VI_DEV ViDev, VI_CHN ViCh)
{
	int ret = -1;
	ret = AW_MPI_VI_DisableVirChn(ViDev, ViCh);
	if (ret < 0) {
		aloge("Disable VI Chn failed,VIDev = %d,VIChn = %d", ViDev, ViCh);
		return ret;
	}
	ret = AW_MPI_VI_DestroyVirChn(ViDev, ViCh);
	if (ret < 0) {
		aloge("Destory VI Chn failed,VIDev = %d,VIChn = %d", ViDev, ViCh);
		return ret;
	}
	return 0;
}

static int ParseCmdLine(int argc, char **argv, SampleTakePictureCmdLineParam *pCmdLinePara)
{
	alogd("sample virvi path:[%s], arg number is [%d]", argv[0], argc);
	int ret = 0;
	int i = 1;
	memset(pCmdLinePara, 0, sizeof(SampleTakePictureCmdLineParam));
	while (i < argc) {
		if (!strcmp(argv[i], "-path")) {
			if (++i >= argc) {
				aloge("fatal error! use -h to learn how to set parameter!!!");
				ret = -1;
				break;
			}
			if (strlen(argv[i]) >= MAX_FILE_PATH_SIZE) {
				aloge("fatal error! file path[%s] too long: [%d]>=[%d]!", argv[i], strlen(argv[i]), MAX_FILE_PATH_SIZE);
			}
			strncpy(pCmdLinePara->mConfigFilePath, argv[i], MAX_FILE_PATH_SIZE - 1);
			pCmdLinePara->mConfigFilePath[MAX_FILE_PATH_SIZE - 1] = '\0';
		} else if (!strcmp(argv[i], "-h")) {
			alogd("CmdLine param:\n"
				"\t-path /home/sample_takePicture.conf\n");
			ret = 1;
			break;
		} else {
			alogd("ignore invalid CmdLine param:[%s], type -h to get how to set parameter!", argv[i]);
		}
		i++;
	}
	return ret;
}

static ERRORTYPE loadConfigPara(SampleTakePictureConfig *pConfig, const char *conf_path)
{
	int ret = 0;
	char *ptr = NULL;
	memset(pConfig, 0, sizeof(SampleTakePictureConfig));
	pConfig->DevNum = 0;
	pConfig->FrameRate = 60;
	pConfig->SrcWidth = 1920;
	pConfig->SrcHeight = 1080;
	pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
	pConfig->OutputFormat = VENC_OUTPUT_SAME_AS_INPUT;
	pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
	pConfig->mJpegWidth = pConfig->SrcWidth;
	pConfig->mJpegHeight = pConfig->SrcHeight;
	strcpy(pConfig->mStoreDirectory, "/mnt/extsd");
	pConfig->mViDropFrmCnt = 0;
	pConfig->mEncodeRotate = 0;
	pConfig->mHorizonFlipFlag = FALSE;

	if (conf_path != NULL) {
		CONFPARSER_S stConfParser;
		ret = createConfParser(conf_path, &stConfParser);
		if (ret < 0) {
			aloge("load conf fail");
			return FAILURE;
		}
		pConfig->DevNum = GetConfParaInt(&stConfParser, CFG_Dev_Num, 0);
		pConfig->FrameRate = GetConfParaInt(&stConfParser, CFG_Frame_Rate, 0);
		pConfig->SrcWidth = GetConfParaInt(&stConfParser, CFG_Src_Width, 0);
		pConfig->SrcHeight = GetConfParaInt(&stConfParser, CFG_Src_Height, 0);
		ptr = (char *)GetConfParaString(&stConfParser, CFG_Src_Format, NULL);
		if (ptr != NULL) {
			if (!strcmp(ptr, "nv21")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
			} else if (!strcmp(ptr, "yv12")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
			} else if (!strcmp(ptr, "nv12")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
			} else if (!strcmp(ptr, "yu12")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
			}
			/* aw compression format */
			else if (!strcmp(ptr, "aw_afbc")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_AFBC;
			} else if (!strcmp(ptr, "aw_lbc_2_0x")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_0X;
			} else if (!strcmp(ptr, "aw_lbc_2_5x")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_5X;
			} else if (!strcmp(ptr, "aw_lbc_1_5x")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_5X;
			} else if (!strcmp(ptr, "aw_lbc_1_0x")) {
				pConfig->SrcFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_0X;
			}
			/* aw_package_422 NOT support */
			// else if (!strcmp(ptr, "aw_package_422"))
			// {
			//     pConfig->PicFormat = MM_PIXEL_FORMAT_YVYU_AW_PACKAGE_422;
			// }
			else {
				aloge("fatal error! wrong src pixfmt:%s", ptr);
				alogw("use the default pixfmt %d", pConfig->SrcFormat);
			}
		}

		ptr = (char *)GetConfParaString(&stConfParser, CFG_Output_Format, NULL);
		if (ptr != NULL) {
			if (!strcmp(ptr, "same_as_input")) {
				pConfig->OutputFormat = VENC_OUTPUT_SAME_AS_INPUT;
			} else if (!strcmp(ptr, "yuv420")) {
				pConfig->OutputFormat = VENC_OUTPUT_YUV420;
			} else if (!strcmp(ptr, "yuv422")) {
				pConfig->OutputFormat = VENC_OUTPUT_YUV422;
			} else if (!strcmp(ptr, "yuv444")) {
				pConfig->OutputFormat = VENC_OUTPUT_YUV444;
			} else {
				aloge("fatal error! wrong output pixfmt:%s", ptr);
				alogw("use the default output pixfmt %d", pConfig->OutputFormat);
			}
		}

		ptr = (char *)GetConfParaString(&stConfParser, CFG_COLOR_SPACE, NULL);
		if (ptr != NULL) {
			if (!strcmp(ptr, "jpeg")) {
				pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
			} else if (!strcmp(ptr, "rec709")) {
				pConfig->mColorSpace = V4L2_COLORSPACE_REC709;
			} else if (!strcmp(ptr, "rec709_part_range")) {
				pConfig->mColorSpace = V4L2_COLORSPACE_REC709_PART_RANGE;
			} else {
				aloge("fatal error! wrong color space:%s", ptr);
				pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
			}
		}

		alogd("srcPixFmt=%d, ColorSpace=%d", pConfig->SrcFormat, pConfig->mColorSpace);

		pConfig->mViDropFrmCnt = GetConfParaInt(&stConfParser, CFG_ViDropFrmCnt, 0);
		alogd("ViDropFrameNum: %d", pConfig->mViDropFrmCnt);

		pConfig->mTakePictureMode = GetConfParaInt(&stConfParser, CFG_TakePictureMode, 0);
		pConfig->mTakePictureNum = GetConfParaInt(&stConfParser, CFG_TakePictureNum, 0);
		pConfig->mTakePictureInterval = GetConfParaInt(&stConfParser, CFG_TakePictureInterval, 0);

		pConfig->mJpegWidth = GetConfParaInt(&stConfParser, CFG_JpegWidth, 0);
		pConfig->mJpegHeight = GetConfParaInt(&stConfParser, CFG_JpegHeight, 0);

		ptr = (char *)GetConfParaString(&stConfParser, CFG_StoreDir, NULL);
		if (ptr)
			strcpy(pConfig->mStoreDirectory, ptr);

		alogd("dev_num=%d, src_width=%d, src_height=%d, frame_rate=%d,"
			"TakePictureMode=%d, TakePictureNum=%d, TakePictureInterval=%d, JpegWidth=%d, JpegHeight=%d, storDir=[%s]",
			pConfig->DevNum, pConfig->SrcWidth, pConfig->SrcHeight, pConfig->FrameRate,
			pConfig->mTakePictureMode, pConfig->mTakePictureNum, pConfig->mTakePictureInterval,
			pConfig->mJpegWidth, pConfig->mJpegHeight, pConfig->mStoreDirectory);

		pConfig->mEncodeRotate = GetConfParaInt(&stConfParser, CFG_ENCODE_ROTATE, 0);
		pConfig->mHorizonFlipFlag = GetConfParaInt(&stConfParser, CFG_MIRROR, 0);
		alogd("rorate:%d, mirror:%d", pConfig->mEncodeRotate, pConfig->mHorizonFlipFlag);

		pConfig->mCropEnable = GetConfParaInt(&stConfParser, CFG_CROP_ENABLE, 0);
		pConfig->mCropRectX = GetConfParaInt(&stConfParser, CFG_CROP_RECT_X, 0);
		pConfig->mCropRectY = GetConfParaInt(&stConfParser, CFG_CROP_RECT_Y, 0);
		pConfig->mCropRectWidth = GetConfParaInt(&stConfParser, CFG_CROP_RECT_WIDTH, 0);
		pConfig->mCropRectHeight = GetConfParaInt(&stConfParser, CFG_CROP_RECT_HEIGHT, 0);

		alogd("venc crop enable:%d, X:%d, Y:%d, Width:%d, Height:%d",
			pConfig->mCropEnable, pConfig->mCropRectX,
			pConfig->mCropRectY, pConfig->mCropRectWidth,
			pConfig->mCropRectHeight);

		pConfig->mThumbWidth = GetConfParaUInt(&stConfParser, CFG_THUMB_WIDTH, 0);
		pConfig->mThumbHeight = GetConfParaUInt(&stConfParser, CFG_THUMB_HEIGHT, 0);
		pConfig->mThumbQuality = GetConfParaInt(&stConfParser, CFG_THUMB_QUALITY, 0);
		pConfig->mThumbSaveFlag = GetConfParaInt(&stConfParser, CFG_THUMB_SAVE_FLAG, 0);
		alogd("venc thumb width:%d, thumb height: %d, thumb quality:%d, save flag:%d",
			pConfig->mThumbWidth, pConfig->mThumbHeight, pConfig->mThumbQuality, pConfig->mThumbSaveFlag);

		pConfig->mEncppEnable = GetConfParaInt(&stConfParser, CFG_EncppEnable, 0);

		destroyConfParser(&stConfParser);
	}
	return SUCCESS;
}

static ERRORTYPE MPPCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event, void *pEventData)
{
	ERRORTYPE ret = SUCCESS;
	TakePicture_Cap_S *pThiz = (TakePicture_Cap_S *)cookie;
	if (MOD_ID_VENC == pChn->mModId) {
		VENC_CHN mVEncChn = pChn->mChnId;

		if (pChn->mChnId != pThiz->mChn) {
			aloge("fatal error! VO chnId[%d]!=[%d]", pChn->mChnId, pThiz->mChn);
		}
		switch (event) {
		case MPP_EVENT_RELEASE_VIDEO_BUFFER:
		{
			VIDEO_FRAME_INFO_S *pVideoFrameInfo = (VIDEO_FRAME_INFO_S *)pEventData;
			if (pThiz->mCurFrameId != pVideoFrameInfo->mId) {
				aloge("fatal error! frameId is not match[%d]!=[%d]!", pThiz->mCurFrameId, pVideoFrameInfo->mId);
			}
			cdx_sem_up(&pThiz->mSemFrameBack);
			break;
		}
		case MPP_EVENT_VENC_BUFFER_FULL:
		{
			alogd("jpeg encoder chn[%d] vbvBuffer full", pChn->mChnId);
			break;
		}
		/*case MPP_EVENT_LINKAGE_ISP2VE_PARAM:
		{
		    Isp2VeLinkageParam stIsp2Ve;
		    memset(&stIsp2Ve, 0, sizeof(Isp2VeLinkageParam));
		    stIsp2Ve.mIspAndVeLinkageEnable = 1;
		    stIsp2Ve.mCameraAdaptiveMovingAndStaticEnable = 0;
		    stIsp2Ve.mVEncChn = mVEncChn;
		    stIsp2Ve.mVipp = pThiz->Dev;
		    stIsp2Ve.pIsp2VeParam = (VencIsp2VeParam *)pEventData;
		    stIsp2Ve.nEncppSharpAttenCoefPer = 100;
		    int ret = setIsp2VeLinkageParam(&stIsp2Ve);
		    if (ret)
		    {
			aloge("fatal error, VEncChn[%d] set Isp2VeLinkageParam failed! ret=%d", mVEncChn, ret);
			return -1;
		    }
		    break;
		}
		case MPP_EVENT_LINKAGE_VE2ISP_PARAM:
		{
		    Ve2IspLinkageParam stVe2Isp;
		    memset(&stVe2Isp, 0, sizeof(Ve2IspLinkageParam));
		    stVe2Isp.mIspAndVeLinkageEnable = 1;
		    stVe2Isp.mVEncChn = mVEncChn;
		    stVe2Isp.mVipp = pThiz->Dev;
		    stVe2Isp.p2Ve2IspParam = (VencVe2IspParam *)pEventData;
		    int ret = setVe2IspLinkageParam(&stVe2Isp);
		    if (ret)
		    {
			aloge("fatal error, VEncChn[%d] set Ve2IspLinkageParam failed! ret=%d", mVEncChn, ret);
			return -1;
		    }
		    break;
		}*/
		case MPP_EVENT_LINKAGE_ISP2VE_PARAM_EXTRA:
		{
			VENC_Isp2VeExtraParam *pExtraParam = (VENC_Isp2VeExtraParam *)pEventData;
			pExtraParam->eEnCameraMove = CAMERA_ADAPTIVE_STATIC;
			break;
		}
		default:
		{
			alogw("fatal error! unknown event[0x%x] from channel[0x%x][0x%x][0x%x]!", event, pChn->mModId, pChn->mDevId, pChn->mChnId);
			ret = ERR_VENC_ILLEGAL_PARAM;
			break;
		}
		}
	} else {
		aloge("fatal error! why modId[0x%x]?", pChn->mModId);
		ret = FAILURE;
	}
	return ret;
}

static int startJpegPicture(TakePicture_Cap_S *pCap)
{
	SampleTakePictureContext *pContext = (SampleTakePictureContext *)pCap->mpContext;

	//call mpi_venc to encode jpeg.
	int result = SUCCESS;
	ERRORTYPE ret;
	ERRORTYPE venc_ret = SUCCESS;
	unsigned int nVbvBufSize = 0;
	unsigned int vbvThreshSize = 0;
	unsigned int picWidth = pContext->mConfigPara.mJpegWidth;
	unsigned int picHeight = pContext->mConfigPara.mJpegHeight;
	unsigned int mPictureNum = 0;

	if (0 == pContext->mConfigPara.mTakePictureMode) {
		alogd("No photos mode.");
		return 0;
	} else if (1 == pContext->mConfigPara.mTakePictureMode) {
		mPictureNum = 1;
		pContext->mTakePicMode = TAKE_PICTURE_MODE_FAST;
		alogd("start jpeg take one picture at once.");
	} else if (2 == pContext->mConfigPara.mTakePictureMode) {
		mPictureNum = pContext->mConfigPara.mTakePictureNum;
		pContext->mTakePicMode = TAKE_PICTURE_MODE_CONTINUOUS;
		alogd("start jpeg continue to take %d pictures.", pContext->mConfigPara.mTakePictureNum);
	} else {
		aloge("fatal error, invalid TakePictureMode %d", pContext->mConfigPara.mTakePictureMode);
		return -1;
	}

	// calc vbv buf size and vbv threshold size
	unsigned int minVbvBufSize = picWidth * picHeight * 3 / 2;
	vbvThreshSize = picWidth * picHeight;
	nVbvBufSize = (picWidth * picHeight * 3 / 2 / 10 * mPictureNum) + vbvThreshSize;
	if (nVbvBufSize < minVbvBufSize) {
		nVbvBufSize = minVbvBufSize;
	}
	if (nVbvBufSize > 16 * 1024 * 1024) {
		alogd("Be careful! vbvSize[%d]MB is too large, decrease to threshSize[%d]MB + 1MB", nVbvBufSize / (1024 * 1024), vbvThreshSize / (1024 * 1024));
		nVbvBufSize = vbvThreshSize + 1 * 1024 * 1024;
	}
	nVbvBufSize = AWALIGN(nVbvBufSize, 1024);

	memset(&pCap->mChnAttr, 0, sizeof(VENC_CHN_ATTR_S));
	pCap->mChnAttr.VeAttr.Type = PT_JPEG;
	pCap->mChnAttr.VeAttr.mVippID = pContext->mConfigPara.DevNum;
	pCap->mChnAttr.VeAttr.AttrJpeg.MaxPicWidth = 0;
	pCap->mChnAttr.VeAttr.AttrJpeg.MaxPicHeight = 0;
	pCap->mChnAttr.VeAttr.AttrJpeg.BufSize = nVbvBufSize;
	pCap->mChnAttr.VeAttr.AttrJpeg.mThreshSize = vbvThreshSize;
	pCap->mChnAttr.VeAttr.AttrJpeg.bByFrame = TRUE;
	pCap->mChnAttr.VeAttr.AttrJpeg.PicWidth = picWidth;
	pCap->mChnAttr.VeAttr.AttrJpeg.PicHeight = picHeight;
	pCap->mChnAttr.VeAttr.AttrJpeg.bSupportDCF = FALSE;
	pCap->mChnAttr.VeAttr.MaxKeyInterval = 1;
	pCap->mChnAttr.VeAttr.SrcPicWidth = pContext->mConfigPara.SrcWidth;
	pCap->mChnAttr.VeAttr.SrcPicHeight = pContext->mConfigPara.SrcHeight;
	pCap->mChnAttr.VeAttr.Field = VIDEO_FIELD_FRAME;
	pCap->mChnAttr.VeAttr.PixelFormat = pContext->mConfigPara.SrcFormat;
	pCap->mChnAttr.VeAttr.OutputFormat = pContext->mConfigPara.OutputFormat;
	pCap->mChnAttr.VeAttr.mColorSpace = pContext->mConfigPara.mColorSpace;
	alogd("pixfmt:0x%x, output_format:0x%x, colorSpace:0x%x", pCap->mChnAttr.VeAttr.PixelFormat, pCap->mChnAttr.VeAttr.OutputFormat, pCap->mChnAttr.VeAttr.mColorSpace);
	pCap->mChnAttr.EncppAttr.eEncppSharpSetting = pContext->mConfigPara.mEncppEnable ? VencEncppSharp_FollowISPConfig : VencEncppSharp_Disable;
	alogd("vencChn:%d, EncppEnable:%d", pCap->mChn, pCap->mChnAttr.EncppAttr.eEncppSharpSetting);
	switch (pContext->mConfigPara.mEncodeRotate) {
	case 90:
		pCap->mChnAttr.VeAttr.Rotate = ROTATE_90;
		break;
	case 180:
		pCap->mChnAttr.VeAttr.Rotate = ROTATE_180;
		break;
	case 270:
		pCap->mChnAttr.VeAttr.Rotate = ROTATE_270;
		break;
	default:
		pCap->mChnAttr.VeAttr.Rotate = ROTATE_NONE;
		break;
	}
	alogd("rotate:%d", pCap->mChnAttr.VeAttr.Rotate);
	bool bSuccessFlag = false;
	pCap->mChn = 0;
	while (pCap->mChn < VENC_MAX_CHN_NUM) {
		ret = AW_MPI_VENC_CreateChn(pCap->mChn, &pCap->mChnAttr);
		if (SUCCESS == ret) {
			bSuccessFlag = true;
			alogd("create venc channel[%d] success!", pCap->mChn);
			break;
		} else if (ERR_VENC_EXIST == ret) {
			alogd("venc channel[%d] is exist, find next!", pCap->mChn);
			pCap->mChn++;
		} else {
			aloge("fatal error! create venc channel[%d] ret[0x%x], find next!", pCap->mChn, ret);
			pCap->mChn++;
		}
	}
	if (false == bSuccessFlag) {
		pCap->mChn = MM_INVALID_CHN;
		aloge("fatal error! create venc channel fail!");
		result = FAILURE;
		goto _err0;
	}

	if (pContext->mConfigPara.mHorizonFlipFlag) {
		AW_MPI_VENC_SetHorizonFlip(pCap->mChn, pContext->mConfigPara.mHorizonFlipFlag);
		alogd("set HorizonFlip %d", pContext->mConfigPara.mHorizonFlipFlag);
	}

	if (pContext->mConfigPara.mCropEnable) {
		VENC_CROP_CFG_S stCropCfg;
		memset(&stCropCfg, 0, sizeof(VENC_CROP_CFG_S));
		stCropCfg.bEnable = pContext->mConfigPara.mCropEnable;
		stCropCfg.Rect.X = pContext->mConfigPara.mCropRectX;
		stCropCfg.Rect.Y = pContext->mConfigPara.mCropRectY;
		stCropCfg.Rect.Width = pContext->mConfigPara.mCropRectWidth;
		stCropCfg.Rect.Height = pContext->mConfigPara.mCropRectHeight;
		AW_MPI_VENC_SetCrop(pCap->mChn, &stCropCfg);
		alogd("set Crop %d, [%d][%d][%d][%d]", stCropCfg.bEnable, stCropCfg.Rect.X, stCropCfg.Rect.Y, stCropCfg.Rect.Width, stCropCfg.Rect.Height);
	}

	MPPCallbackInfo cbInfo;
	cbInfo.cookie = (void *)pCap;
	cbInfo.callback = (MPPCallbackFuncType)&MPPCallbackWrapper;
	AW_MPI_VENC_RegisterCallback(pCap->mChn, &cbInfo);

	memset(&pCap->mJpegParam, 0, sizeof(VENC_PARAM_JPEG_S));
	pCap->mJpegParam.Qfactor = 90;
	AW_MPI_VENC_SetJpegParam(pCap->mChn, &pCap->mJpegParam);
	AW_MPI_VENC_ForbidDiscardingFrame(pCap->mChn, TRUE);

	VENC_IspVeLinkAttr stIspVeLinkAttr;
	memset(&stIspVeLinkAttr, 0, sizeof(VENC_IspVeLinkAttr));
	stIspVeLinkAttr.bEnableIsp2Ve = TRUE;
	stIspVeLinkAttr.bEnableVe2Isp = FALSE;
	stIspVeLinkAttr.nVipp = pCap->Dev;
	AW_MPI_VENC_EnableIspVeLink(pCap->mChn, &stIspVeLinkAttr);
	alogd("VencChn[%d] ispVeLink:%d-%d-%d", pCap->mChn, stIspVeLinkAttr.bEnableIsp2Ve, stIspVeLinkAttr.bEnableVe2Isp,
		stIspVeLinkAttr.nVipp);

	venc_ret = AW_MPI_VENC_StartRecvPic(pCap->mChn);
	if (SUCCESS != venc_ret) {
		aloge("fatal error:%x jpegEnc AW_MPI_VENC_StartRecvPic", venc_ret);
		result = FAILURE;
	}

	memset(&pCap->mExifInfo, 0, sizeof(VENC_EXIFINFO_S));
	time_t t;
	struct tm *tm_t;
	time(&t);
	tm_t = localtime(&t);
	snprintf((char *)pCap->mExifInfo.DateTime, MM_DATA_TIME_LENGTH, "%4d:%02d:%02d %02d:%02d:%02d",
		tm_t->tm_year + 1900, tm_t->tm_mon + 1, tm_t->tm_mday,
		tm_t->tm_hour, tm_t->tm_min, tm_t->tm_sec);

	if ((pContext->mConfigPara.mThumbWidth > 0) && (pContext->mConfigPara.mThumbHeight > 0)) {
		pCap->mExifInfo.ThumbWidth = pContext->mConfigPara.mThumbWidth;
		pCap->mExifInfo.ThumbHeight = pContext->mConfigPara.mThumbHeight;
	} else {
		pCap->mExifInfo.ThumbWidth = 320;
		pCap->mExifInfo.ThumbHeight = 240;
		alogw("Warning: mThumbWidth[%d] or mThumbHeight[%d] config value invalid, use the default value: width[%d], height[%d]",
			pContext->mConfigPara.mThumbWidth, pContext->mConfigPara.mThumbHeight,
			pCap->mExifInfo.ThumbWidth, pCap->mExifInfo.ThumbHeight);
	}

	if ((pContext->mConfigPara.mThumbQuality >= 20) && (pContext->mConfigPara.mThumbQuality <= 100)) {
		pCap->mExifInfo.thumb_quality = pContext->mConfigPara.mThumbQuality;
	} else {
		pCap->mExifInfo.thumb_quality = 60; // use default value
		alogw("Warning: thumb quality config value[%d] out of range[20, 100], use the default value[%d]",
			pContext->mConfigPara.mThumbQuality, pCap->mExifInfo.thumb_quality);
	}
	pCap->mExifInfo.Orientation = 0;
	//pCap->mExifInfo.fr32FNumber = FRACTION32(10, 26);
	pCap->mExifInfo.FNumber.num = 26;
	pCap->mExifInfo.FNumber.den = 10;
	pCap->mExifInfo.MeteringMode = METERING_MODE_AVERAGE;
	//pCap->mExifInfo.fr32FocalLength = FRACTION32(100, 228);
	pCap->mExifInfo.FocalLength.num = 228;
	pCap->mExifInfo.FocalLength.den = 100;
	pCap->mExifInfo.WhiteBalance = 0;
	pCap->mExifInfo.FocalLengthIn35mmFilm = 18;
	pCap->mExifInfo.resolution_x.num = 12;
	pCap->mExifInfo.resolution_x.den = 1;
	pCap->mExifInfo.resolution_y.num = 12;
	pCap->mExifInfo.resolution_y.den = 1;
	strcpy((char *)pCap->mExifInfo.ImageName, "aw-photo");
	AW_MPI_VENC_SetJpegExifInfo(pCap->mChn, &pCap->mExifInfo);

	alogd("start jpeg take picture");

	return result;

_err0:
	return result;
}

static int saveJpegPicture(TakePicture_Cap_S *pCap, VIDEO_FRAME_INFO_S *pFrameInfo, int jpegTestCnt, int continuousPictureCnt)
{
	SampleTakePictureContext *pContext = (SampleTakePictureContext *)pCap->mpContext;

	//call mpi_venc to encode jpeg.
	int result = SUCCESS;
	ERRORTYPE ret;

	pCap->mCurFrameId = pFrameInfo->mId;
	mpp_camera_pic *mpp_camera_pic_data = pCap->camera_pic_data;

	AW_MPI_VENC_SendFrame(pCap->mChn, pFrameInfo, 0);
	//cdx_sem_down(&mSemFrameBack);
	ret = cdx_sem_down_timedwait(&pCap->mSemFrameBack, 10 * 1000);
	if (ret != 0) {
		aloge("fatal error! jpeg encode error[0x%x]", ret);
		result = FAILURE;
	}

	ret = AW_MPI_VENC_GetStream(pCap->mChn, &pCap->mOutStream, 1000);
	if (ret != SUCCESS) {
		aloge("fatal error! why get stream fail?");
		result = FAILURE;
	} else {
		if (1 == pContext->mConfigPara.mThumbSaveFlag) {
			AW_MPI_VENC_GetJpegThumbBuffer(pCap->mChn, &pCap->mJpegThumbBuf);
			aloge("Not save Jpeg Thumb\n");
		}

		if (mpp_camera_pic_data) {
			mpp_camera_pic_data->pic_size = pCap->mOutStream.mpPack[0].mLen0
				+ pCap->mOutStream.mpPack[0].mLen1
				+ pCap->mOutStream.mpPack[0].mLen2;
			mpp_camera_pic_data->pic_buff = calloc(mpp_camera_pic_data->pic_size, sizeof(char));

			memcpy(mpp_camera_pic_data->pic_buff,
				pCap->mOutStream.mpPack[0].mpAddr0,
				pCap->mOutStream.mpPack[0].mLen0);

			memcpy(mpp_camera_pic_data->pic_buff + pCap->mOutStream.mpPack[0].mLen0,
				pCap->mOutStream.mpPack[0].mpAddr1,
				pCap->mOutStream.mpPack[0].mLen1);

			memcpy(mpp_camera_pic_data->pic_buff + pCap->mOutStream.mpPack[0].mLen0 + pCap->mOutStream.mpPack[0].mLen1,
				pCap->mOutStream.mpPack[0].mpAddr2,
				pCap->mOutStream.mpPack[0].mLen2);
			alogd("mpp_camera_pic_data->pic_size = %d\n", mpp_camera_pic_data->pic_size);

			if (mpp_camera_pic_data->pic_save_flags == 1) {
				alogd("store jpeg to file\n");
				//make file name, e.g., /mnt/extsd/pic[0].jpg
				char strFilePath[MAX_FILE_PATH_SIZE];
				// snprintf(strFilePath, MAX_FILE_PATH_SIZE, "%s/pic[%d][%d].jpg", pContext->mConfigPara.mStoreDirectory, jpegTestCnt, continuousPictureCnt);
				snprintf(strFilePath, MAX_FILE_PATH_SIZE, "%s/%s", pContext->mConfigPara.mStoreDirectory, DEFAULT_JPG_NAME);

				FILE *fpPic = fopen(strFilePath, "wb");
				if (fpPic != NULL) {
					if (pCap->mOutStream.mpPack[0].mpAddr0 != NULL && pCap->mOutStream.mpPack[0].mLen0 > 0) {
						fwrite(pCap->mOutStream.mpPack[0].mpAddr0, 1, pCap->mOutStream.mpPack[0].mLen0, fpPic);
						alogd("virAddr0=[%p], length=[%d]", pCap->mOutStream.mpPack[0].mpAddr0, pCap->mOutStream.mpPack[0].mLen0);
					}
					if (pCap->mOutStream.mpPack[0].mpAddr1 != NULL && pCap->mOutStream.mpPack[0].mLen1 > 0) {
						fwrite(pCap->mOutStream.mpPack[0].mpAddr1, 1, pCap->mOutStream.mpPack[0].mLen1, fpPic);
						alogd("virAddr1=[%p], length=[%d]", pCap->mOutStream.mpPack[0].mpAddr1, pCap->mOutStream.mpPack[0].mLen1);
					}
					if (pCap->mOutStream.mpPack[0].mpAddr2 != NULL && pCap->mOutStream.mpPack[0].mLen2 > 0) {
						fwrite(pCap->mOutStream.mpPack[0].mpAddr2, 1, pCap->mOutStream.mpPack[0].mLen2, fpPic);
						alogd("virAddr2=[%p], length=[%d]", pCap->mOutStream.mpPack[0].mpAddr2, pCap->mOutStream.mpPack[0].mLen2);
					}
					//fsync(fpPic);
					fclose(fpPic);
					alogd("store jpeg in file[%s]", strFilePath);
				} else {
					aloge("fatal error! open file[%s] fail! errno(%d)", strFilePath, errno);
				}
			}
		} else {
			aloge("mpp_camera_pic_data is NULL\n");
		}
	}

	ret = AW_MPI_VENC_ReleaseStream(pCap->mChn, &pCap->mOutStream);
	if (ret != SUCCESS) {
		aloge("fatal error! why release stream fail(0x%x)?", ret);
		result = FAILURE;
	}

	return result;
}

static int stopJpegPicture(TakePicture_Cap_S *pCap)
{
	int result = SUCCESS;

	AW_MPI_VENC_StopRecvPic(pCap->mChn);
	//can't reset channel now, because in non-tunnel mode, mpi_venc will force release out frames, but we don't want
	//those out frames to be released before we return them.
	//AW_MPI_VENC_ResetChn(mChn);
	AW_MPI_VENC_DestroyChn(pCap->mChn);
	pCap->mChn = MM_INVALID_CHN;

	alogd("stop jpeg take picture");

	return result;
}

static void *GetCSIFrameThread(void *pArg)
{
	VI_DEV ViDev;
	VI_CHN ViCh;
	int ret = 0;
	int frm_cnt = 0;
	char isRunFlag = 1;

	// take pictures
	uint64_t mContinuousPictureStartTime = 0;   //unit:ms, start continuousPicture time.
	uint64_t mContinuousPictureLast = 0;    //unit:ms, next picture time.
	uint64_t mContinuousPictureInterval = 0;   //unit:ms
	int mJpegTestCnt = 0;
	int mContinuousPictureCnt = 0;

	TakePicture_Cap_S *pCap = (TakePicture_Cap_S *)pArg;
	SampleTakePictureContext *pContext = (SampleTakePictureContext *)pCap->mpContext;
	ViDev = pCap->Dev;
	ViCh = pCap->Chn;
	alogd("Cap threadid=0x%lx, ViDev = %d, ViCh = %d", pCap->thid, ViDev, ViCh);

	ret = startJpegPicture(pCap);
	if (0 != ret) {
		aloge("fatal error, startJpegPicture failed!");
		return NULL;
	}

	while (isRunFlag) {
		// vi get frame
		if ((ret = AW_MPI_VI_GetFrame(ViDev, ViCh, &pCap->pstFrameInfo, pCap->s32MilliSec)) != 0) {
			// printf("VI Get Frame failed!\n");
			continue;
		}

		frm_cnt++;
		if (frm_cnt % 60 == 0) {
			time_t now;
			struct tm *timenow;
			time(&now);
			timenow = localtime(&now);
			alogd("Cap threadid=0x%lx, ViDev=%d,VirVi=%d,mpts=%lld; local time is %s", pCap->thid, ViDev, ViCh, pCap->pstFrameInfo.VFrame.mpts, asctime(timenow));
		}

		// take pictures
		if (TAKE_PICTURE_MODE_FAST == pContext->mTakePicMode) {
			if (mJpegTestCnt >= pContext->mConfigPara.mTakePictureNum) {
				alogd("one shot mode test end, take %d pictures", pContext->mConfigPara.mTakePictureNum);
				isRunFlag = 0;
			}
			bool bPermit = false;
			if (0 == mContinuousPictureStartTime) {
				mContinuousPictureStartTime = CDX_GetSysTimeUsMonotonic() / 1000;
				mContinuousPictureLast = mContinuousPictureStartTime;
				mContinuousPictureInterval = pContext->mConfigPara.mTakePictureInterval;
				bPermit = true;
			} else {
				if (mContinuousPictureInterval <= 0) {
					bPermit = true;
				} else {
					uint64_t nCurTime = CDX_GetSysTimeUsMonotonic() / 1000;
					if (nCurTime >= mContinuousPictureLast + mContinuousPictureInterval) {
						alogd("capture picture, curTm[%lld]ms, [%lld][%lld]", nCurTime, mContinuousPictureLast, mContinuousPictureInterval);
						bPermit = true;
					}
				}
			}
			if (bPermit) {
				saveJpegPicture(pCap, &pCap->pstFrameInfo, mJpegTestCnt, 0);
				mJpegTestCnt++;
				mContinuousPictureLast += mContinuousPictureInterval;
			}
		} else if (TAKE_PICTURE_MODE_CONTINUOUS == pContext->mTakePicMode) {
			bool bPermit = false;
			if (0 == mContinuousPictureStartTime) {
				mContinuousPictureStartTime = CDX_GetSysTimeUsMonotonic() / 1000;
				mContinuousPictureLast = mContinuousPictureStartTime;
				mContinuousPictureInterval = pContext->mConfigPara.mTakePictureInterval;
				mContinuousPictureCnt = 0;
				bPermit = true;
				alogd("start continous picture, will take [%d]pics, interval[%llu]ms, curTm[%lld]ms",
					pContext->mConfigPara.mTakePictureNum, mContinuousPictureInterval, mContinuousPictureLast);
			} else {
				if (mContinuousPictureInterval <= 0) {
					bPermit = true;
				} else {
					uint64_t nCurTime = CDX_GetSysTimeUsMonotonic() / 1000;
					if (nCurTime >= mContinuousPictureLast + mContinuousPictureInterval) {
						alogd("capture picture, curTm[%lld]ms, [%lld][%lld]", nCurTime, mContinuousPictureLast, mContinuousPictureInterval);
						bPermit = true;
					}
				}
			}
			if (bPermit) {
				saveJpegPicture(pCap, &pCap->pstFrameInfo, 0, mContinuousPictureCnt);
				mContinuousPictureCnt++;
				if (mContinuousPictureCnt >= pContext->mConfigPara.mTakePictureNum) {
					alogd("continuous shooting mode test end, take %d pictures", pContext->mConfigPara.mTakePictureNum);
					isRunFlag = 0;
				} else {
					mContinuousPictureLast = mContinuousPictureStartTime + mContinuousPictureCnt * mContinuousPictureInterval;
				}
			}
		} else {
			aloge("fatal error! any other take picture mode[0x%x]?", pContext->mTakePicMode);
		}

		// vi release frame
		AW_MPI_VI_ReleaseFrame(ViDev, ViCh, &pCap->pstFrameInfo);
	}

	stopJpegPicture(pCap);

	return NULL;
}

static int initVirVi_Cap_S(TakePicture_Cap_S *pThiz)
{
	memset(pThiz, 0, sizeof(TakePicture_Cap_S));
	cdx_sem_init(&pThiz->mSemFrameBack, 0);
	VENC_PACK_S *pEncPack = (VENC_PACK_S *)malloc(sizeof(VENC_PACK_S));
	memset(pEncPack, 0, sizeof(VENC_PACK_S));
	pThiz->mOutStream.mpPack = pEncPack;
	pThiz->mOutStream.mPackCount = 1;
	return 0;
}

static int destroyVirVi_Cap_S(TakePicture_Cap_S *pThiz)
{
	free(pThiz->mOutStream.mpPack);
	pThiz->mOutStream.mpPack = NULL;
	pThiz->mOutStream.mPackCount = 0;
	cdx_sem_deinit(&pThiz->mSemFrameBack);
	return 0;
}

int vipp_dev = 0, virvi_chn = 0;

#if ISP_RUN
int iIspDev = 0;
#endif

SampleTakePictureContext *pContext = NULL;

int mpp_camera_capture(void *pic_data)
{
	int ret = 0, result = 0;
	mpp_camera_pic *mpp_camera_pic_data = (mpp_camera_pic *)pic_data;
	printf("Sample takePicture buile time = %s, %s.\r\n", __DATE__, __TIME__);

	if (!pContext) {
		aloge("mpp camera not init!\n");
		return -1;
	}

	for (virvi_chn = 0; virvi_chn < 1; virvi_chn++) {
		initVirVi_Cap_S(&pContext->privCap[vipp_dev][virvi_chn]);
		pContext->privCap[vipp_dev][virvi_chn].Dev = pContext->mConfigPara.DevNum;
		pContext->privCap[vipp_dev][virvi_chn].Chn = virvi_chn;
		pContext->privCap[vipp_dev][virvi_chn].s32MilliSec = 5000;  // 2000;
		pContext->privCap[vipp_dev][virvi_chn].mpContext = (void *)pContext;
		pContext->privCap[vipp_dev][virvi_chn].camera_pic_data = mpp_camera_pic_data; // only one piece pic

		ret = hal_virvi_start(vipp_dev, virvi_chn, NULL); /* For H264 */
		if (ret != 0) {
			aloge("virvi start failed!");
			result = -1;
			goto _exit;
		}
		pContext->privCap[vipp_dev][virvi_chn].thid = 0;
		ret = pthread_create(&pContext->privCap[vipp_dev][virvi_chn].thid, NULL, GetCSIFrameThread, (void *)&pContext->privCap[vipp_dev][virvi_chn]);
		if (ret < 0) {
			alogd("pthread_create failed, Dev[%d], Chn[%d].\n", pContext->privCap[vipp_dev][virvi_chn].Dev, pContext->privCap[vipp_dev][virvi_chn].Chn);
			continue;
		} else {
			alogd("vipp[%d]virChn[%d]: get csi frame thread id=[0x%lx]", vipp_dev, virvi_chn, pContext->privCap[vipp_dev][virvi_chn].thid);
		}
	}

	for (virvi_chn = 0; virvi_chn < 1; virvi_chn++) {
		pthread_join(pContext->privCap[vipp_dev][virvi_chn].thid, NULL);
	}
	for (virvi_chn = 0; virvi_chn < 1; virvi_chn++) {
		ret = hal_virvi_end(vipp_dev, virvi_chn);
		if (ret != 0) {
			aloge("virvi end failed!");
			result = -1;
			goto _exit;
		}
	}
	for (virvi_chn = 0; virvi_chn < 1; virvi_chn++) {
		destroyVirVi_Cap_S(&pContext->privCap[vipp_dev][virvi_chn]);
	}
_exit:
	alogd("%s test result: %s", __func__, ((0 == result) ? "success" : "fail"));
	return result;
}

int mpp_camera_init(void)
{
	CHATBOX_INFO("camera_init...\n");
	int ret = 0, result = 0;
	pContext = (SampleTakePictureContext *)malloc(sizeof(SampleTakePictureContext));
	if (NULL == pContext) {
		aloge("fatal error, malloc failed! size %d", sizeof(SampleTakePictureContext));
		result = -1;
		goto _exit;
	}
	memset(pContext, 0, sizeof(SampleTakePictureContext));

	/* parse config file. */
	if (loadConfigPara(&pContext->mConfigPara, DEFAULT_SAMPLE_VIRVI_CONF_PATH) != SUCCESS) {
		aloge("fatal error! no config file or parse conf file fail");
		result = -1;
		goto _exit;
	}
	vipp_dev = pContext->mConfigPara.DevNum;

	printf("======================================.\n");
	system("cat /proc/meminfo | grep Committed_AS");
	printf("======================================.\n");
	/* start mpp systerm */
	MPP_SYS_CONF_S mSysConf;
	memset(&mSysConf, 0, sizeof(MPP_SYS_CONF_S));
	mSysConf.nAlignWidth = 32;
	AW_MPI_SYS_SetConf(&mSysConf);
	ret = AW_MPI_SYS_Init();
	if (ret < 0) {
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
	AW_MPI_ISP_Run(iIspDev);
#endif
	AW_MPI_VI_EnableVipp(vipp_dev);
	return 0;
_exit:
	if (pContext) {
		free(pContext);
	}
	alogd("%s test result: %s", __func__, ((0 == result) ? "success" : "fail"));
	return result;
}

int mpp_camera_deinit(void)
{
	CHATBOX_INFO("camera_deinit...\n");
	int ret = 0;
	AW_MPI_VI_DisableVipp(vipp_dev);
#if ISP_RUN
	AW_MPI_ISP_Stop(iIspDev);
#endif
	AW_MPI_VI_DestroyVipp(vipp_dev);
	/* exit mpp systerm */
	ret = AW_MPI_SYS_Exit();
	if (ret < 0) {
		aloge("sys exit failed!");
	}
	if (pContext) {
		free(pContext);
	}
	return 0;
}
