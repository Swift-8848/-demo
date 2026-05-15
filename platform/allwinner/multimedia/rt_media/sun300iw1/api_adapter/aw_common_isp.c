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
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#include "awrt_log.h"
#include "aw_util.h"
#include "aw_common_isp.h"

static int IspChnlTesting[AW_ISP_DEVICE_NUM];

// 人脸框位置权重
static unsigned short ae_face_weight_win[16] = {
	1,     1,     1,     1,
	1,     2,     2,     1,
	1,     2,     2,     1,
	1,     1,     1,     1
};

// 多人脸场景的人脸位置权重
static short ae_face_pos_weight_win[64] = {
	1, 1, 1, 1, 1, 1, 1, 1,
	1, 3, 3, 3, 3, 3, 3, 1,
	1, 3, 6, 6, 6, 6, 3, 1,
	1, 3, 6, 8, 8, 6, 3, 1,
	1, 3, 6, 8, 8, 6, 3, 1,
	1, 3, 6, 6, 6, 6, 3, 1,
	1, 3, 3, 3, 3, 3, 3, 1,
	1, 1, 1, 1, 1, 1, 1, 1
};

void ispTestAeMode(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeMode, Current ae_mode = %d\n", pIspTestContext->mTestAeCfg.mAeMode);
	if (pIspTestContext->mTestAeCfg.mAeMode != EXP_MANUAL) {
		pIspTestContext->mTestAeCfg.mAeMode = EXP_MANUAL;
		/* set ae_mode to 1 for manual ae */
		AWVideoInput_SetAeMode(pIspTestContext->mTetstIspChannelId, EXP_MANUAL);
		/* set exp */
		AWVideoInput_SetSensorExp(pIspTestContext->mTetstIspChannelId, 8000);
		/* set gain */
		AWVideoInput_SetSensorGain(pIspTestContext->mTetstIspChannelId, 16);
	} else {
		/* reset to auto AE */
		pIspTestContext->mTestAeCfg.mAeMode = EXP_AUTO;
		AWVideoInput_SetAeMode(pIspTestContext->mTetstIspChannelId, EXP_AUTO);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestAeExpBias(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeExpBias, mExpBais = %d\n", pIspTestContext->mTestAeCfg.mExpBais);
	/* exp_bias_qmenu[] = { -4, -3, -2, -1, 0, 1, 2, 3, 4} */
	// AW_MPI_ISP_AE_SetExposureBias(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mExpBais);
	if (++pIspTestContext->mTestAeCfg.mExpBais > 8) {
		pIspTestContext->mTestAeCfg.mExpBais = 0;
		/* reset to 0 */
		// AW_MPI_ISP_AE_SetExposureBias(pIspTestContext->mTetstIspChannelId, 4);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestAeIsoSensitive(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeIsoSensitive, mIsoSensitive = %d\n", pIspTestContext->mTestAeCfg.mIsoSensitive);
	/* iso_qmenu[] = { 100, 200, 400, 800, 1600, 3200, 6400} */
	// AW_MPI_ISP_AE_SetISOSensitiveMode(pIspTestContext->mTetstIspChannelId, ISO_MANUAL);
	// AW_MPI_ISP_AE_SetISOSensitive(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mIsoSensitive);
	if (++pIspTestContext->mTestAeCfg.mIsoSensitive > 7) {
		pIspTestContext->mTestAeCfg.mIsoSensitive = 0;
		// AW_MPI_ISP_AE_SetISOSensitiveMode(pIspTestContext->mTetstIspChannelId, ISO_AUTO);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestAeMetering(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeMetering, mAeMetering = %d\n", pIspTestContext->mTestAeCfg.mAeMetering);
	/*
		enum ae_metering_mode {
			AE_METERING_MODE_AVERAGE    = 0,
			AE_METERING_MODE_CENTER     = 1,
			AE_METERING_MODE_SPOT       = 2,
			AE_METERING_MODE_MATRIX     = 3, default
		};
	*/
	AWVideoInput_SetAeMeteringMode(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mAeMetering);
	if (--pIspTestContext->mTestAeCfg.mAeMetering < 0) {
		pIspTestContext->mTestAeCfg.mAeMetering = RT_EXPOSURE_METERING_MATRIX;
		AWVideoInput_SetAeMeteringMode(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mAeMetering);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestAeEvIdx(IspApiTestCtrlConfig *pIspTestContext)
{
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_MAX_EV_IDX;
	AWVideoInput_GetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	aw_logd("ispTestAeEvIdx, mAeMaxEvIdx = %d, ready to set mAeEvIdx = mAeMaxEvIdx - 2\n", pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_max_ev_idx);
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_ev_idx = pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_max_ev_idx - 2;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_EV_IDX;
	AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
}

void ispTestAeLock(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeLock, mAeLock = %d\n", pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_lock);
	if (!pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_lock) {
		/* AE LOCK */
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_lock = true;
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_AE_LOCK;
		AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	} else {
        /* reset to AE UNLOCK */
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_lock = false;
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_AE_LOCK;
		AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestAeTable(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeTable\n");
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table = malloc(sizeof(struct ae_table_info));
	memset(pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table, 0, sizeof(struct ae_table_info));
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->length = 1;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ev_step = 30;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->shutter_shift = 30;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ae_tbl[0].min_exp = 8000;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ae_tbl[0].max_exp = 20;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ae_tbl[0].min_gain = 256;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ae_tbl[0].max_gain = 256;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ae_tbl[0].min_iris = 266;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table->ae_tbl[0].max_iris = 266;
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_AE_TABLE;
	AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	free(pIspTestContext->isp_ctrl_attr.isp_attr_cfg.ae_table);
	pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
}

void ispTestAeScene(IspApiTestCtrlConfig *pIspTestContext)
{
	// aw_logd("ispTestAeScene, mAeScene = %d\n", pIspTestContext->mTestAeCfg.mAeScene);
	// AW_MPI_ISP_SetScene(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mAeScene);
	// if (++pIspTestContext->mTestAeCfg.mAeScene > 2) {
		// pIspTestContext->mTestAeCfg.mAeScene = 0;
		// AW_MPI_ISP_SetScene(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mAeScene);
		// pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	// }
}

void ispTestAeFlicker(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAeFlicker, mAeFlicker = %d\n", pIspTestContext->mTestAeCfg.mAeFlicker);
	AWVideoInput_SetPowerLineFreq(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mAeFlicker);
	if (--pIspTestContext->mTestAeCfg.mAeFlicker == RT_FREQUENCY_DISABLED) {
		pIspTestContext->mTestAeCfg.mAeFlicker = RT_FREQUENCY_AUTO;
		aw_logd("ispTestAeFlicker, RT_FREQUENCY_AUTO = %d\n", RT_FREQUENCY_AUTO);
		AWVideoInput_SetPowerLineFreq(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mAeFlicker);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestFaceAe(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestFaceAe, mTiggerFaceAeForTest = %d\n", pIspTestContext->mTestAeCfg.mTiggerFaceAeForTest);
	if (++pIspTestContext->mTestAeCfg.mTiggerFaceAeForTest < 5) {
		/* config face roi rgn */
		pIspTestContext->mTestAeCfg.mFaceRoiRgn[0].nLeft = 320;
		pIspTestContext->mTestAeCfg.mFaceRoiRgn[0].nTop = 180;
		pIspTestContext->mTestAeCfg.mFaceRoiRgn[0].nWidth = 50;
		pIspTestContext->mTestAeCfg.mFaceRoiRgn[0].nHeight = 50;
		/* enable faceAE */
		pIspTestContext->mTestAeCfg.mFaceAeInfo.enable = true;
		pIspTestContext->mTestAeCfg.mFaceAeInfo.vaild_face_num = 1;
		memcpy(&pIspTestContext->mTestAeCfg.mFaceAeInfo.face_roi_rgn, &pIspTestContext->mTestAeCfg.mFaceRoiRgn,
			FASTBOOT_AE_FACE_MAX_NUM * sizeof(VencRect));
		pIspTestContext->mTestAeCfg.mFaceAeInfo.face_ae_target = 55;	//配置当前场景的人脸期望亮度
		pIspTestContext->mTestAeCfg.mFaceAeInfo.face_ae_speed = 31;	// 配置收敛速度
		pIspTestContext->mTestAeCfg.mFaceAeInfo.face_ae_delay_cnt = 40;	// 配置延迟恢复帧数
		pIspTestContext->mTestAeCfg.mFaceAeInfo.face_down_percent = 55;	//配置人脸期望亮度向下偏移百分比，百分比越低效果越明显，越容易过曝
		pIspTestContext->mTestAeCfg.mFaceAeInfo.face_up_percent = 20;	//配置人脸期望亮度向上偏移百分比，百分比越低效果越明显
		pIspTestContext->mTestAeCfg.mFaceAeInfo.ae_face_block_weight = 70;//配置多人脸场景下，人脸块数数量权重大小
		pIspTestContext->mTestAeCfg.mFaceAeInfo.ae_over_face_max_exp_control = 20;//配置多人脸过亮抑制权重
		memcpy(&pIspTestContext->mTestAeCfg.mFaceAeInfo.ae_face_win_weight, ae_face_weight_win, 16 * sizeof(unsigned short));
		memcpy(&pIspTestContext->mTestAeCfg.mFaceAeInfo.ae_face_pos_weight, ae_face_pos_weight_win, 64 * sizeof(short));
		aw_logd("mRes: %dx%d\n", pIspTestContext->mTestAeCfg.mRes.src_width, pIspTestContext->mTestAeCfg.mRes.src_height);
		AWVideoInput_SetIspFaceAeCfg(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mFaceAeInfo, pIspTestContext->mTestAeCfg.mRes);
	} else {
		pIspTestContext->mTestAeCfg.mTiggerFaceAeForTest = 0;
		/* close faceAE */
		pIspTestContext->mTestAeCfg.mFaceAeInfo.vaild_face_num = 0;
		pIspTestContext->mTestAeCfg.mFaceAeInfo.enable = false;
		memset(&pIspTestContext->mTestAeCfg.mFaceAeInfo.face_roi_rgn, 0, FASTBOOT_AE_FACE_MAX_NUM * sizeof(VencRect));
		AWVideoInput_SetIspFaceAeCfg(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestAeCfg.mFaceAeInfo, pIspTestContext->mTestAeCfg.mRes);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestAwbMode(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestAwbMode, Current awb_mode = %d\n", pIspTestContext->mTetstAwbCfg.mAwbMode);
	if (!pIspTestContext->mTetstAwbCfg.mAwbMode) {
		pIspTestContext->mTetstAwbCfg.mAwbMode = 1;
		// /* set awb_mode to 1 for manual awb */
		// AW_MPI_ISP_AWB_SetMode(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbMode);
		// pIspTestContext->mTetstAwbCfg.mAwbColorTemp = 6500;
		// pIspTestContext->mTetstAwbCfg.mAwbGain.r_gain = 580;
		// pIspTestContext->mTetstAwbCfg.mAwbGain.b_gain = 380;
		// pIspTestContext->mTetstAwbCfg.mAwbGain.gr_gain = 256;
		// pIspTestContext->mTetstAwbCfg.mAwbGain.gb_gain = 256;
		// AW_MPI_ISP_AWB_SetColorTemp(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbColorTemp);
		// AW_MPI_ISP_AWB_SetRGain(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbGain.r_gain);
		// AW_MPI_ISP_AWB_SetBGain(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbGain.b_gain);
		// AW_MPI_ISP_AWB_SetGrGain(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbGain.gr_gain);
		// AW_MPI_ISP_AWB_SetGbGain(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbGain.gb_gain);
	} else {
		/* reset to auto AWB */
		pIspTestContext->mTetstAwbCfg.mAwbMode = 0;
		// AW_MPI_ISP_AWB_SetMode(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTetstAwbCfg.mAwbMode);
		// pIspTestContext->mTetstAwbCfg.mAwbMode = WB_MANUAL;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
		}
}

void ispTestSpecBrightess(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecBrightess, mBrightess = %d\n", pIspTestContext->mTestSpecEffectCfg.mBrightess);
	AWVideoInput_SetBrightness(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mBrightess);
	pIspTestContext->mTestSpecEffectCfg.mBrightess += 64;
	if (pIspTestContext->mTestSpecEffectCfg.mBrightess > 512) {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mBrightess = 256;
		AWVideoInput_SetBrightness(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mBrightess);
		pIspTestContext->mTestSpecEffectCfg.mBrightess = 0;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecContrast(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecContrast, mContrast = %d\n", pIspTestContext->mTestSpecEffectCfg.mContrast);
	AWVideoInput_SetContrast(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mContrast);
	pIspTestContext->mTestSpecEffectCfg.mContrast += 64;
	if (pIspTestContext->mTestSpecEffectCfg.mContrast > 512) {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mContrast = 256;
		AWVideoInput_SetContrast(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mContrast);
		pIspTestContext->mTestSpecEffectCfg.mContrast = 0;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecSaturation(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecSaturation, mSaturation = %d\n", pIspTestContext->mTestSpecEffectCfg.mSaturation);
	AWVideoInput_SetSaturation(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mSaturation);
	pIspTestContext->mTestSpecEffectCfg.mSaturation += 64;
	if (pIspTestContext->mTestSpecEffectCfg.mSaturation > 768) {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mSaturation = 256;
		AWVideoInput_SetSaturation(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mSaturation);
		pIspTestContext->mTestSpecEffectCfg.mSaturation = 0;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecSharpness(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecSharpness, mSharpness = %d\n", pIspTestContext->mTestSpecEffectCfg.mSharpness);
	if (pIspTestContext->mTestSpecEffectCfg.mSharpness == 0) {
		pIspTestContext->mTestSpecEffectCfg.mSharpness = 1;
	}
		AWVideoInput_SetSharpness(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mSharpness);
		pIspTestContext->mTestSpecEffectCfg.mSharpness += 512;
		if (pIspTestContext->mTestSpecEffectCfg.mSharpness > 4095) {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mSharpness = 256;
		AWVideoInput_SetSharpness(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mSharpness);
		pIspTestContext->mTestSpecEffectCfg.mSharpness = 1;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecHue(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecHue, mHue = %d\n", pIspTestContext->mTestSpecEffectCfg.mHue);
	AWVideoInput_SetHue(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mHue);
	pIspTestContext->mTestSpecEffectCfg.mHue += 51;
	if (pIspTestContext->mTestSpecEffectCfg.mHue > 255) {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mHue = 0;
		AWVideoInput_SetHue(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mHue);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecPltmStren(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecPltmStren, mPltmStren = %d\n", pIspTestContext->isp_ctrl_attr.isp_attr_cfg.pltmwdr_level);
	if (pIspTestContext->isp_ctrl_attr.isp_attr_cfg.pltmwdr_level == 0) {
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.pltmwdr_level = -2500;
	}
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_PLTMWDR_STR;
	AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.pltmwdr_level += 1000;
	if (pIspTestContext->isp_ctrl_attr.isp_attr_cfg.pltmwdr_level > 2500) {
		/* reset to default value */
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.pltmwdr_level = 0;
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_PLTMWDR_STR;
		AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpec2dnrStren(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpec2dnrStren, m2dnrStren = %d\n", pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level);
	if (pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level == 0) {
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level = 1;
	}
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_DN_STR;
	AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level += 512;
	if (pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level > 4095) {
		/* reset to default value */
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level = 256;
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_DN_STR;
		AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.denoise_level = 1;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpec3dnrStren(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpec3dnrStren, m3dnrStren = %d\n", pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level);
	if (pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level == 0) {
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level = 1;
	}
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_3DN_STR;
	AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
	pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level += 512;
	if (pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level > 4095) {
		/* reset to default value */
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level = 256;
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.cfg_id = ISP_CTRL_3DN_STR;
		AWVideoInput_SetIspAttrCfg(pIspTestContext->mTetstIspChannelId, &pIspTestContext->isp_ctrl_attr);
		pIspTestContext->isp_ctrl_attr.isp_attr_cfg.tdf_level = 1;
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecColorEffect(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecColorEffect, mColorStyle = %d\n", pIspTestContext->mTestSpecEffectCfg.mColorStyle);
	// AW_MPI_ISP_SetColorEffect(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mColorStyle);
	if (++pIspTestContext->mTestSpecEffectCfg.mColorStyle > 6) {
		/* reset to default value */
		// pIspTestContext->mTestSpecEffectCfg.mColorStyle = ISP_COLORFX_NONE;
		// AW_MPI_ISP_SetColorEffect(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mColorStyle);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecMirror(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecMirror, mMirror = %d\n", pIspTestContext->mTestSpecEffectCfg.mMirror);
	if (!pIspTestContext->mTestSpecEffectCfg.mMirror) {
		pIspTestContext->mTestSpecEffectCfg.mMirror = true;
		AWVideoInput_SetHFlip(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mMirror);
	} else {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mMirror = false;
		AWVideoInput_SetHFlip(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mMirror);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

void ispTestSpecFlip(IspApiTestCtrlConfig *pIspTestContext)
{
	aw_logd("ispTestSpecFlip, mFlip = %d\n", pIspTestContext->mTestSpecEffectCfg.mFlip);
	if (!pIspTestContext->mTestSpecEffectCfg.mFlip) {
		pIspTestContext->mTestSpecEffectCfg.mFlip = true;
		AWVideoInput_SetVFlip(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mFlip);
	} else {
		/* reset to default value */
		pIspTestContext->mTestSpecEffectCfg.mFlip = false;
		AWVideoInput_SetVFlip(pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestSpecEffectCfg.mFlip);
		pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask] = 1;
	}
}

static void (*taskFunctions[])(IspApiTestCtrlConfig *pIspTestContext) = {
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeMode,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeExpBias,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeIsoSensitive,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeMetering,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeEvIdx,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeLock,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeTable,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeScene,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAeFlicker,
	(void (*)(IspApiTestCtrlConfig *))&ispTestFaceAe,
	(void (*)(IspApiTestCtrlConfig *))&ispTestAwbMode,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecBrightess,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecContrast,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecSaturation,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecSharpness,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecHue,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecPltmStren,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpec2dnrStren,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpec3dnrStren,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecColorEffect,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecMirror,
	(void (*)(IspApiTestCtrlConfig *))&ispTestSpecFlip
};

static int initIspTasks(IspApiTestCtrlConfig *pIspTestContext)
{
	int i;

	pIspTestContext->mIspApiTask.mTasksNum = sizeof(taskFunctions) / sizeof(taskFunctions[0]);
	aw_logd("mTasksNum: %d, TEST_TOTAL = %d, TEST_ISP_ALL = 0x%x\n", pIspTestContext->mIspApiTask.mTasksNum, TEST_TOTAL, TEST_ISP_ALL);
	if (pIspTestContext->mIspApiTask.mTasksNum > TEST_TOTAL) {
		aw_loge("mTasksNum: %d is more than MAX_TASKS\n", pIspTestContext->mIspApiTask.mTasksNum);
		return -1;
	}
	for (i = 0; i < pIspTestContext->mIspApiTask.mTasksNum; i++) {
		pIspTestContext->mIspApiTask.tasks[i] = taskFunctions[i];
		pIspTestContext->mIspApiTask.completed[i] = 0;
	}
	pIspTestContext->mTestAeCfg.mAeFlicker = RT_FREQUENCY_AUTO;

	return 0;
}

static int ispTestFunc(IspApiTestCtrlConfig *pIspTestContext)
{
	if (pIspTestContext->mIspApiTask.mCurrentTask >= 0 && pIspTestContext->mIspApiTask.mCurrentTask < pIspTestContext->mIspApiTask.mTasksNum) {
		if (pIspTestContext->mIspApiTask.mtaskSchedule & (1 << pIspTestContext->mIspApiTask.mCurrentTask)) {
			aw_logd("mTasksNum = 0x%x, mCurrentTask = %d, mtaskSchedule = %d\n",
				pIspTestContext->mIspApiTask.mTasksNum, pIspTestContext->mIspApiTask.mCurrentTask, pIspTestContext->mIspApiTask.mtaskSchedule);
			pIspTestContext->mIspApiTask.tasks[pIspTestContext->mIspApiTask.mCurrentTask](pIspTestContext);
			if (pIspTestContext->mIspApiTask.completed[pIspTestContext->mIspApiTask.mCurrentTask]) {
				pIspTestContext->mIspApiTask.mCurrentTask++;
			}
		} else {
			// aw_logd("It will check next task...\n");
			pIspTestContext->mIspApiTask.mCurrentTask++;
		}
	}
	if (pIspTestContext->mIspApiTask.mCurrentTask > (pIspTestContext->mIspApiTask.mTasksNum - 1)) {
		aw_logd("It will reset mIspApiTask\n");
		pIspTestContext->mIspApiTask.mCurrentTask = 0;
		for (int i = 0; i < pIspTestContext->mIspApiTask.mTasksNum; i++) {
			pIspTestContext->mIspApiTask.completed[i] = 0;
		}
		pIspTestContext->mTestAeCfg.mAeFlicker = RT_FREQUENCY_AUTO;
	}

	return 0;
}

static void* ispTestThread(void *arg)
{
	IspApiTestCtrlConfig *pIspTestContext = (IspApiTestCtrlConfig *)arg;

	while(1)
	{
		ispTestFunc(pIspTestContext);
		usleep(pIspTestContext->mTestIntervalMs * 1000);
	}

	return NULL;
}

static int ispTestThreadCreate(IspApiTestCtrlConfig *pIspTestContext)
{
	int ret;
	char strThreadName[32];

	ret = pthread_create(&pIspTestContext->ispTestThreadId, NULL, ispTestThread, (void *)pIspTestContext);
	if (ret < 0) {
		aw_loge("IspTestThreadCreate failed!\n");
		return -1;
	} else {
		snprintf(strThreadName, 32, "isp%d_TestThread", pIspTestContext->mTetstIspChannelId);
		pthread_setname_np(pIspTestContext->ispTestThreadId, strThreadName);
		aw_logd("IspTestThreadCreate done\n");
	}

	return 0;
}

static int parserTestCtrlConfig(IspApiTestCtrlConfig *pIspTestContext)
{
	if (!pIspTestContext) {
		aw_loge("pIspTestContext is NULL, could not parser config!!!\n");
		return -1;
	}

	if (pIspTestContext->mTetstIspChannelId >= AW_ISP_DEVICE_NUM) {
		aw_loge("mTetstIspChannelId: %d is invaild!!!\n", pIspTestContext->mTetstIspChannelId);
		return -1;
	}

	if (pIspTestContext->mTestIntervalMs <= 500) {
		aw_loge("Please set mTestIntervalMs more than 500 ms\n");
		return -1;
	}
	aw_logd("####### mTetstIspChannelId: %d, mTetstIspChannelId: %d ms\n",
	pIspTestContext->mTetstIspChannelId, pIspTestContext->mTestIntervalMs);

	return 0;
}

int ispApiTestInit(IspApiTestCtrlConfig *pIspTestContext)
{
	if (!pIspTestContext) {
		aw_loge("pIspTestContext is NULL, please check it!!!\n");
		return -1;
	}

	if (parserTestCtrlConfig(pIspTestContext) < 0) {
		aw_loge("parserTestCtrlConfig failed!\n");
		return -1;
	}

	if (IspChnlTesting[pIspTestContext->mTetstIspChannelId]++ > 0) {
		aw_logd("ISP%d is testing, will not create new one\n", pIspTestContext->mTetstIspChannelId);
		return 0;
	}

	if (ispTestThreadCreate(pIspTestContext) < 0) {
		IspChnlTesting[pIspTestContext->mTetstIspChannelId]--;
		aw_loge("IspTestThreadCreate failed!\n");
		return -1;
	}

	if (initIspTasks(pIspTestContext) < 0) {
		aw_loge("initIspTasks failed!\n");
		ispApiTestExit(pIspTestContext);
		return -1;
	}
	aw_logd("ispApiTestInit done\n");

	return 0;
}

int ispApiTestExit(IspApiTestCtrlConfig *pIspTestContext)
{
	if (!pIspTestContext) {
		aw_loge("pIspTestContext is NULL, please check it!!!\n");
		return -1;
	}
	IspChnlTesting[pIspTestContext->mTetstIspChannelId]--;
	pthread_cancel(pIspTestContext->ispTestThreadId);
	aw_logd("ispApiTestExit done\n");

	return 0;
}

#ifdef DEBUG_VIDEO
int debug_systm_call(char *command)
{
	if (command == NULL) {
		aw_loge("Invaild command!!!\n");
		return -1;
	}
	system(command);

	return 0;
}

static int updateSunxiDumpDump(unsigned int regsBase, unsigned int regsEnd)
{
    int fd;
    char buffer[128];
    ssize_t num_written;

    fd = open(SUXI_DUMP_DUMP_PATH, O_WRONLY);
    if (fd == -1) {
        perror("Error opening file");
        return -1;
    }

    sprintf(buffer, "0x%x, 0x%x", regsBase, regsEnd);
    num_written = write(fd, buffer, strlen(buffer));
    if (num_written == -1) {
        perror("Error writing to file");
        return -1;
    }
    close(fd);

    return 0;
}

static int debug_read_regs(unsigned int regsBase, unsigned int regsEnd)
{
	int fd;
	char buffer[BUF_SIZE];
	ssize_t bytes_read;

    if (regsEnd < regsBase) {
        aw_loge("regsEnd:%x < regsBase:%x", regsEnd, regsBase);
        return -1;
    }

    updateSunxiDumpDump(regsBase, regsEnd);
    fd = open(SUXI_DUMP_DUMP_PATH, O_RDONLY | O_NONBLOCK);
    if (fd == -1) {
        perror("Error opening file");
        return -1;
    }

    while ((bytes_read = read(fd, buffer, BUF_SIZE)) > 0) {
        write(STDOUT_FILENO, buffer, bytes_read);
    }

    if (bytes_read == -1) {
        perror("Error reading file");
        close(fd);
        return -1;
    }
    close(fd);

    return 0;
}

int debug_cat_dmesg(void)
{
	int ret;

	ret = debug_systm_call("dmesg");
	if (ret < 0) {
		aw_loge("cat vi failed!\n");
		return -1;
	}

	return 0;
}

int debug_cat_rtos_log(void)
{
	int ret;

	ret = debug_systm_call("cat /sys/kernel/debug/remoteproc/remoteproc0/aw_trace_log");
	if (ret < 0) {
		aw_loge("cat rtos log failed!\n");
		return -1;
	}

	return 0;
}

int debug_cat_vi(void)
{
	int ret;

	ret = debug_systm_call("cat /sys/kernel/debug/mpp/vi");
	if (ret < 0) {
		aw_loge("cat vi failed!\n");
		return -1;
	}

	return 0;
}

int debug_cat_ve(void)
{
	int ret;

	ret = debug_systm_call("cat /sys/kernel/debug/mpp/ve");
	if (ret < 0) {
		aw_loge("cat ve failed!\n");
		return -1;
	}

	return 0;
}

void debug_cat_regs(void)
{
	// parser
	debug_read_regs(MIPIA_PARSER_REGS_BASE, MIPIA_PARSER_REGS_BASE + 0x200);

	// mipi payload
	debug_read_regs(MIPIA_PAYLOAD_REGS_BASE, MIPIA_PAYLOAD_REGS_BASE + 0x1ff);

	// mipi phy
	debug_read_regs(MIPIA_PHY_REGS_BASE, MIPIA_PHY_REGS_BASE + 0xff);

	// isp
	debug_read_regs(ISP_REGS_BASE, ISP_REGS_BASE + 0x480);
}

void debug_dump_allinfo(void)
{
	if (!cat_flag) {
		debug_cat_dmesg();
		debug_cat_rtos_log();
		debug_cat_vi();
		debug_cat_ve();
		debug_cat_regs();
		cat_flag = true;
	}
}
#endif