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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/time.h>
#include <zbar.h>

#include <wifimg.h>
#include <wifi_log.h>
#include <linkd.h>
#include <os/linkd_qrcode.h>

static int get_wifi_substring(char *pstart, char *pend, char *substring)
{
	char *ptmp = NULL;
	char *psubstringend = NULL;
	int psubstrlen = 0;

	if ((NULL == pstart) || (NULL == pend) || (pstart >= pend) || (NULL == substring)) {
		WMG_ERROR("fatal error! invali param\n");
		return -1;
	}

	ptmp = pstart;
	while (ptmp <= pend) {
		psubstringend = strstr(ptmp, ";");
		if (NULL != psubstringend) {
			// if substring include ';'
			if (*(psubstringend - 1) != '\\') {
				WMG_DEBUG("find the end of substring\n");
				break;
			} else {
				ptmp = psubstringend + 1;
				psubstringend = NULL;
			}
		} else {
			WMG_ERROR("fatal error! can not find the end of substring\n");
			break;
		}
	}

	if (NULL == psubstringend) {
		return -1;
	}

	// for example, substring is "S:MyNetworkSSID", we need "MyNetworkSSID"
	psubstrlen = psubstringend - pstart - 2;
	strncpy(substring, pstart + 2, psubstrlen);
	substring[psubstrlen] = '\0';

	return 0;
}

static int get_wifi_info(const char *qrdata, char *ssid, char *psk)
{
	char *pssidstart = NULL;
	char *ppasswordstart = NULL;
	char *pqrdataend = NULL;

	pqrdataend = qrdata + strlen(qrdata);
	pssidstart = strstr(qrdata, "S:");
	ppasswordstart = strstr(qrdata, "P:");
	if(!get_wifi_substring(pssidstart, pqrdataend, ssid) &&
			!get_wifi_substring(ppasswordstart, pqrdataend, psk)) {
		WMG_INFO("get wifi ssid:%s, password:%s\n", ssid, psk);
		return 0;
	}

	return -1;
}

static int hal_virvi_start(VI_DEV ViDev, VI_CHN ViCh, void *pAttr)
{
	int ret = -1;

	ret = AW_MPI_VI_CreateVirChn(ViDev, ViCh, pAttr);
	if (ret < 0) {
		WMG_ERROR("Create VI Chn failed,VIDev = %d, VIChn = %d\n", ViDev, ViCh);
		return ret;
	}
	ret = AW_MPI_VI_SetVirChnAttr(ViDev, ViCh, pAttr);
	if (ret < 0) {
		WMG_ERROR("Set VI ChnAttr failed,VIDev = %d,VIChn = %d\n", ViDev, ViCh);
		return ret;
	}
	ret = AW_MPI_VI_EnableVirChn(ViDev, ViCh);
	if (ret < 0) {
		WMG_ERROR("VI Enable VirChn failed,VIDev = %d, VIChn = %d\n", ViDev, ViCh);
		return ret;
	}

	return 0;
}

static int hal_virvi_end(VI_DEV ViDev, VI_CHN ViCh)
{
	int ret = -1;
	ret = AW_MPI_VI_DisableVirChn(ViDev, ViCh);
	if (ret < 0) {
		WMG_ERROR("Disable VI Chn failed,VIDev = %d, VIChn = %d\n", ViDev, ViCh);
		return ret;
	}
	ret = AW_MPI_VI_DestroyVirChn(ViDev, ViCh);
	if (ret < 0) {
		WMG_ERROR("Destory VI Chn failed,VIDev = %d, VIChn = %d\n", ViDev, ViCh);
		return ret;
	}
	return 0;
}

static void judgeCaptureFormat(char *pFormatConf, PIXEL_FORMAT_E *pcapFormat)
{
	if (NULL != pFormatConf) {
		if (!strcmp(pFormatConf, "nv21")) {
			*pcapFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
		}
		else if (!strcmp(pFormatConf, "yv12")) {
			*pcapFormat = MM_PIXEL_FORMAT_YVU_PLANAR_420;
		}
		else if (!strcmp(pFormatConf, "nv12")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
		}
		else if (!strcmp(pFormatConf, "yu12")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_PLANAR_420;
		}
		/* aw compression format */
		else if (!strcmp(pFormatConf, "aw_afbc")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_AW_AFBC;
		}
		else if (!strcmp(pFormatConf, "aw_lbc_2_0x")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_0X;
		}
		else if (!strcmp(pFormatConf, "aw_lbc_2_5x")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_2_5X;
		}
		else if (!strcmp(pFormatConf, "aw_lbc_1_5x")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_5X;
		}
		else if (!strcmp(pFormatConf, "aw_lbc_1_0x")) {
			*pcapFormat = MM_PIXEL_FORMAT_YUV_AW_LBC_1_0X;
		}
		else {
			WMG_ERROR("fatal error! wrong src pixfmt:%s\n", pFormatConf);
			WMG_ERROR("use the default pixfmt %d\n", *pcapFormat);
		}
	}
}

static ERRORTYPE loadConfigPara(SampleIdentifyQRCodeConfig *pConfig, const char *conf_path)
{
	int ret = 0;
	char *ptr = NULL;

	if (NULL == pConfig) {
		WMG_ERROR("fatal error! param is null\n");
		return FAILURE;
	}

	memset(pConfig, 0, sizeof(SampleIdentifyQRCodeConfig));
	pConfig->DevNum = 0;
	pConfig->FrameRate = 60;
	pConfig->SrcWidth = 1920;
	pConfig->SrcHeight = 1080;
	pConfig->SrcFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
	pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
	pConfig->mViDropFrmCnt = 0;

	if (conf_path != NULL) {
		CONFPARSER_S stConfParser;
		ret = createConfParser(conf_path, &stConfParser);
		if(ret < 0) {
			WMG_ERROR("load conf fail\n");
			return FAILURE;
		}
		pConfig->DevNum = GetConfParaInt(&stConfParser, CFG_Dev_Num, 0);
		pConfig->FrameRate = GetConfParaInt(&stConfParser, CFG_Frame_Rate, 0);
		pConfig->SrcWidth = GetConfParaInt(&stConfParser, CFG_Src_Width, 0);
		pConfig->SrcHeight = GetConfParaInt(&stConfParser, CFG_Src_Height, 0);
		ptr = (char*)GetConfParaString(&stConfParser, CFG_Src_Format, NULL);
		judgeCaptureFormat(ptr, &pConfig->SrcFormat);

		ptr = (char *)GetConfParaString(&stConfParser, CFG_COLOR_SPACE, NULL);
		if (ptr != NULL) {
			if (!strcmp(ptr, "jpeg")) {
				pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
			}
			else if (!strcmp(ptr, "rec709")) {
				pConfig->mColorSpace = V4L2_COLORSPACE_REC709;
			}
			else if (!strcmp(ptr, "rec709_part_range")) {
				pConfig->mColorSpace = V4L2_COLORSPACE_REC709_PART_RANGE;
			}
			else {
				WMG_ERROR("fatal error! wrong color space:%s\n", ptr);
				pConfig->mColorSpace = V4L2_COLORSPACE_JPEG;
			}
		}

		WMG_INFO("srcPixFmt=%d, ColorSpace=%d\n", pConfig->SrcFormat, pConfig->mColorSpace);

		pConfig->mViDropFrmCnt = GetConfParaInt(&stConfParser, CFG_ViDropFrmCnt, 0);
		WMG_INFO("ViDropFrameNum: %d\n", pConfig->mViDropFrmCnt);

		WMG_INFO("dev_num=%d, src_width=%d, src_height=%d, frame_rate=%d\n",
		pConfig->DevNum, pConfig->SrcWidth, pConfig->SrcHeight, pConfig->FrameRate);

		pConfig->mEncppEnable = GetConfParaInt(&stConfParser, CFG_EncppEnable, 0);
		WMG_INFO("mEncppEnable[%d]\n", pConfig->mEncppEnable);

		destroyConfParser(&stConfParser);
	}

	return SUCCESS;
}

int qrcode_wait(IdentifyQRCode_Cap_S *privCap, char *ssid_buf, char *psk_buf)
{
	uint64_t pStartTime = 0;	// unit: ms
	uint64_t pTestDuration = 0; // unit: ms
	VI_DEV ViDev;
	VI_CHN ViCh;
	int ret = 0;
	int ImgScanret = 0;
	int get_ssid_psk = -1;

	IdentifyQRCode_Cap_S *pCap = (IdentifyQRCode_Cap_S *)privCap;
	SampleIdentifyQRCodeContext *pContext = (SampleIdentifyQRCodeContext*)pCap->mpContext;
	ViDev = pCap->Dev;
	ViCh = pCap->Chn;
	WMG_INFO("ViDev = %d, ViCh = %d\n", ViDev, ViCh);

	zbar_image_scanner_t *scanner = zbar_image_scanner_create();
	if (!scanner) {
		WMG_ERROR("fatal error! create zbar image scanner fail!\n");
		return get_ssid_psk;
	}

	if(zbar_image_scanner_set_config(scanner, ZBAR_QRCODE, ZBAR_CFG_ENABLE, 1) != 0) {
		WMG_ERROR("fatal error! zbar_image_scanner_set_config failed\n");
		return get_ssid_psk;
	}

	pStartTime = CDX_GetSysTimeUsMonotonic() / 1000;
	pTestDuration = pContext->mConfigPara.mTestDuration * 1000;
	while (!pCap->mThExitFlag) {
		if ((CDX_GetSysTimeUsMonotonic() / 1000 - pStartTime) >= pTestDuration) {
			WMG_ERROR("scanner QRCode fail! scan timeout\n");
			break;
		}

		// vi get frame
		if ((ret = AW_MPI_VI_GetFrame(ViDev, ViCh, &pCap->pstFrameInfo, pCap->s32MilliSec)) != 0) {
			WMG_ERROR("GetFrame Failed %d\n", ret);
			continue;
		}

		zbar_image_t *image = zbar_image_create();
		if(NULL == image) {
			WMG_ERROR("fatal error! zbar_image_create failed\n");
			continue;
		}
		if (NULL == pCap->pstFrameInfo.VFrame.mpVirAddr[0]) {
			WMG_ERROR("mpVirAddr[0] is null\n");
			continue;
		}
		unsigned int pWidth = pCap->pstFrameInfo.VFrame.mWidth;
		unsigned int pHeight = pCap->pstFrameInfo.VFrame.mHeight;
		WMG_INFO("viraddr[%p] width[%d], height[%d]\n", pCap->pstFrameInfo.VFrame.mpVirAddr[0], pWidth, pHeight);
		zbar_image_set_format(image, *(unsigned long *)"Y800");
		zbar_image_set_size(image, pWidth, pHeight);
		zbar_image_set_data(image, (const void *)pCap->pstFrameInfo.VFrame.mpVirAddr[0], pWidth * pHeight, NULL);

		/* scan the image for barcodes */
		zbar_scan_image(scanner, image);
		for(zbar_symbol_t* symbol = zbar_image_first_symbol(image); symbol; symbol = zbar_symbol_next(symbol)) {
			/* do something useful with results */
			zbar_symbol_type_t type = zbar_symbol_get_type(symbol);
			const char *data = zbar_symbol_get_data(symbol);

			WMG_DEBUG("decoded %s symbol \"%s\"\n", zbar_get_symbol_name(type), data);
			if (strstr(data, "WIFI") != NULL) {
				WMG_DEBUG("find WIFI QR code\n");
				get_ssid_psk = get_wifi_info(data, ssid_buf, psk_buf);
			} else {
				WMG_ERROR("find QR code isn't WIFI\n");
			}

			ImgScanret = 1;
		}

		/* clean up */
		zbar_image_destroy(image);
		// vi release frame
		AW_MPI_VI_ReleaseFrame(ViDev, ViCh, &pCap->pstFrameInfo);

		if (1 == ImgScanret) {
			break;
		}

		usleep(100000);
	}

	zbar_image_scanner_destroy(scanner);

	if (!ImgScanret) {
		WMG_ERROR("get Frame fail or scanner QRCode fail!\n");
	}

	return get_ssid_psk;
}

SampleIdentifyQRCodeContext * qrcode_mpp_init(void)
{
	int ret = 0;
	int result = 0;

	WMG_INFO("Sample takePicture buile time = %s, %s.\n", __DATE__, __TIME__);
	SampleIdentifyQRCodeContext *pContext = (SampleIdentifyQRCodeContext*)malloc(sizeof(SampleIdentifyQRCodeContext));
	if (NULL == pContext) {
		WMG_ERROR("fatal error, malloc failed! size %d\n", sizeof(SampleIdentifyQRCodeContext));
		result = -1;
		goto _exit;
	}
	memset(pContext, 0, sizeof(SampleIdentifyQRCodeContext));

	char *pConfigFilePath;

	pConfigFilePath = DEFAULT_SAMPLE_VIRVI_CONF_PATH;
	/* parse config file. */
	if(loadConfigPara(&pContext->mConfigPara, pConfigFilePath) != SUCCESS) {
		WMG_ERROR("fatal error! no config file or parse conf file fail\n");
		result = -1;
		goto _exit;
	}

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
		WMG_ERROR("sys Init failed!\n");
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
	AW_MPI_VI_CreateVipp(pContext->mConfigPara.DevNum);
	AW_MPI_VI_SetVippAttr(pContext->mConfigPara.DevNum, &stAttr);
	pContext->mConfigPara.ispdev = 0;
	AW_MPI_ISP_Run(pContext->mConfigPara.ispdev);
	AW_MPI_VI_EnableVipp(pContext->mConfigPara.DevNum);

	WMG_INFO("start init virvi cap\n");
	pContext->privCap.Dev = pContext->mConfigPara.DevNum;
	pContext->privCap.s32MilliSec = 5000;
	pContext->privCap.mpContext = (void*)pContext;
	pContext->privCap.mThExitFlag = 0;
	ret = hal_virvi_start(pContext->mConfigPara.DevNum, pContext->privCap.Chn, NULL); /* For H264 */
	if(ret != 0) {
		WMG_ERROR("virvi start failed!\n");
		result = -1;
		goto _destroy;
	}

	return pContext;

_destroy:
	AW_MPI_VI_DisableVipp(pContext->mConfigPara.DevNum);
	AW_MPI_ISP_Stop(pContext->mConfigPara.ispdev);
	AW_MPI_VI_DestroyVipp(pContext->mConfigPara.DevNum);
	/* exit mpp systerm */
	ret = AW_MPI_SYS_Exit();
	if (ret < 0) {
		WMG_ERROR("sys exit failed!\n");
		result = -1;
	}

_exit:
	if (pContext) {
		free(pContext);
	}
	WMG_DEBUG("test result: %s", ((0 == result) ? "success" : "fail"));
	return NULL;

}

int qrcode_mpp_deinit(SampleIdentifyQRCodeContext *pContext)
{
	int ret = 0;
	int result = 0;

	ret = hal_virvi_end(pContext->mConfigPara.DevNum , pContext->privCap.Chn);
	if (ret != 0) {
		WMG_ERROR("virvi end failed!");
		result = -1;
	}
	AW_MPI_VI_DisableVipp(pContext->mConfigPara.DevNum);
	AW_MPI_ISP_Stop(pContext->mConfigPara.ispdev);
	AW_MPI_VI_DestroyVipp(pContext->mConfigPara.DevNum);
	/* exit mpp systerm */
	ret = AW_MPI_SYS_Exit();
	if (ret < 0) {
		WMG_ERROR("sys exit failed!\n");
	}

	if (pContext) {
		free(pContext);
	}
	WMG_DEBUG("test result: %s", ((0 == ret) ? "success" : "fail"));
	return ret;
}

void *_qrcode_mode_main_loop(void *arg)
{
	pthread_detach(pthread_self());
	WMG_INFO("support qrcode mode config net(%lu)\n", pthread_self());
	proto_main_loop_para_t *main_loop_para = (proto_main_loop_para_t *)arg;
	int wait_second = main_loop_para->wait_second;
	int get_ssid_psk = -1;
	char ssid_buf[SSID_MAX_LEN] = {0};
	char psk_buf[PSK_MAX_LEN] = {0};
	wifi_linkd_result_t linkd_result;

	SampleIdentifyQRCodeContext *pContext = qrcode_mpp_init();

	if( pContext ==  NULL) {
		WMG_ERROR("mpp init error\n");
		return NULL;
	}
	if (wait_second <= 0) {
		wait_second = DEFAULT_SECOND;
	}
	pContext->mConfigPara.mTestDuration = wait_second;
	get_ssid_psk = qrcode_wait(&pContext->privCap, ssid_buf, psk_buf);
	qrcode_mpp_deinit(pContext);
	if(!get_ssid_psk) {
		linkd_result.ssid = ssid_buf;
		linkd_result.psk = psk_buf;
		main_loop_para->result_cb(&linkd_result, pthread_self());
	} else {
		main_loop_para->result_cb(NULL, pthread_self());
	}
	return NULL;
}
