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


#ifndef _AW_ISP_H_
#define _AW_ISP_H_

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/time.h>

#include "AW_VideoInput_API.h"

#define AW_ISP_DEVICE_NUM 2

// #define DEBUG_VIDEO
#ifdef DEBUG_VIDEO
static bool cat_flag;
#define BUF_SIZE 1024
#define SUXI_DUMP_DUMP_PATH "/sys/class/sunxi_dump/dump"
#define MIPIA_PARSER_REGS_BASE 0x45820000
#define MIPIB_PARSER_REGS_BASE 0x45821000
#define MIPIA_PHY_REGS_BASE 0x45810100
#define MIPIB_PHY_REGS_BASE 0x45810200
#define MIPIA_PAYLOAD_REGS_BASE 0x45811000
#define MIPIB_PAYLOAD_REGS_BASE 0x45811400
#define ISP_REGS_BASE 0x45900000

int debug_cat_vi(void);
int debug_cat_ve(void);
void debug_cat_regs(void);
void debug_dump_allinfo(void);
#endif

enum exposure_mode {
	EXP_AUTO = 0,
	EXP_MANUAL = 1,
};

enum iso_mode {
	ISO_MANUAL = 0,
	ISO_AUTO,
};

enum rt_exposure_metering {
	RT_EXPOSURE_METERING_AVERAGE		= 0,
	RT_EXPOSURE_METERING_CENTER_WEIGHTED	= 1,
	RT_EXPOSURE_METERING_SPOT		= 2,
	RT_EXPOSURE_METERING_MATRIX		= 3,
};

typedef enum {
	ISP_AE_MDOE = 1 << 0,
	ISP_AE_EXP_BAIS = 1 << 1,
	ISP_AE_ISO_SENSITIVE = 1 << 2,
	ISP_AE_METERING = 1 << 3,
	ISP_AE_EV_IDX = 1 << 4,
	ISP_AE_LOCK = 1 << 5,
	ISP_AE_TABLE = 1 << 6,
	ISP_AE_SCENE = 1 << 7,
	ISP_AE_FLICKER = 1 << 8,
	ISP_AE_FACE_AE = 1 << 9,
	ISP_AWB_MODE = 1 << 10,
	ISP_SPEC_BRIGHTNESS = 1 << 11,
	ISP_SPEC_CONTRAST = 1 << 12,
	ISP_SPEC_SATURATION = 1 << 13,
	ISP_SPEC_SHARPNESS = 1 << 14,
	ISP_SPEC_HUE = 1 << 15,
	ISP_SPEC_PLTM = 1 << 16,
	ISP_SPEC_2DNR = 1 << 17,
	ISP_SPEC_3DNR = 1 << 18,
	ISP_SPEC_COLOR_EFFECT = 1 << 19,
	ISP_SPEC_MIRROR = 1 << 20,
	ISP_SPEC_FLIP = 1 << 21,
	TEST_ISP_ALL = (1 << 22) - 1,
	TEST_TOTAL = 22
} TestType;

typedef struct IspAeTestCfg {
	unsigned int mAeMode;
	unsigned int mExpBais;
	unsigned int mIsoSensitive;
	int mAeMetering;
	int mAeEvIdx;
	int mAeMaxEvIdx;
	unsigned int mAeLock;
	struct ae_table_info mAeTable;
	// enum ae_table_mode mAeScene;
	RT_POWER_LINE_FREQUENCY mAeFlicker;
	AWVideoInput_FaceAeInfo mFaceAeInfo;
	VencRect mFaceRoiRgn[FASTBOOT_AE_FACE_MAX_NUM];
	AWVideoInput_VideoSrcRes mRes;
	unsigned int mTiggerFaceAeForTest;
} IspAeTestCfg;

typedef struct IspAwbTestCfg {
	unsigned int mAwbMode;
	unsigned int mAwbColorTemp;
	// struct isp_wb_gain mAwbGain;
} IspAwbTestCfg;

typedef struct IspSpecEffectTestCfg {
	int mBrightess;
	int mContrast;
	int mSaturation;
	int mSharpness;
	int mHue;
	int mPltmStren;
	int m2dnrStren;
	int m3dnrStren;
	int mColorStyle;
	int mMirror;
	int mFlip;
} IspSpecEffectTestCfg;

typedef struct IspApiTaskConfig {
	void (*tasks[TEST_TOTAL])();
	int completed[TEST_TOTAL];
	int mTasksNum;
	int mCurrentTask;
	int mtaskSchedule;
} IspApiTaskConfig;

typedef struct IspApiTestCtrlConfig {
	unsigned int mTestIntervalMs;
	unsigned int mTetstIspChannelId;
	pthread_t ispTestThreadId;
	IspApiTaskConfig mIspApiTask;
	IspAeTestCfg mTestAeCfg;
	IspAwbTestCfg mTetstAwbCfg;
	IspSpecEffectTestCfg mTestSpecEffectCfg;
	RTIspCtrlAttr isp_ctrl_attr;
} IspApiTestCtrlConfig;

int ispApiTestInit(IspApiTestCtrlConfig *pIspTestContext);
int ispApiTestExit(IspApiTestCtrlConfig *pIspTestContext);

#endif

