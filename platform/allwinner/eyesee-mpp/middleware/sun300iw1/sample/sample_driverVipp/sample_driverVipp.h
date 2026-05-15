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
#ifndef _SAMPLE_DRIVERVIPP_H_
#define _SAMPLE_DRIVERVIPP_H_

#include <stdbool.h>
#include <pthread.h>

#include <linux/videodev2.h>
#include <linux/media.h>

#include <base_list_type.h>

#define MAX_FILE_PATH_SIZE (256)

typedef struct SampleDriverVippConfig
{
    int mDevId;
    int mCaptureWidth;
    int mCaptureHeight;
    enum v4l2_buf_type mV4L2BufType;	//V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE
    enum v4l2_memory mV4L2MemType;  //V4L2_MEMORY_MMAP
    int mV4L2BufNum;
    int mPixFmt;	//V4L2_PIX_FMT_NV21
    int mFrameRate;
    int mTestFrameCount;  //0 mean infinite

	int mStoreCount;	//the picture number of storing. 0 means don't store pictures.
	int mStoreInterval;	//n: store one picture of n pictures.
	char mStoreDirectory[MAX_FILE_PATH_SIZE];   //e.g.: /mnt/extsd
}SampleDriverVippConfig;

typedef struct MediaEntityInfo
{
    struct media_entity_desc mKernelDesc;
    char mDevName[32];
    int mFd;
    struct list_head mList;
}MediaEntityInfo;

typedef struct VippVideoPlane {
    unsigned int bytesused;
	unsigned int size;
	int dma_fd;
	void *mem;
	unsigned int  mem_phy;
}VippVideoPlane;

typedef struct VippVideoBuffer {
	unsigned int index;
	unsigned int bytesused;
	unsigned int frame_cnt;
	unsigned int exp_time;
	struct timeval timestamp;
	bool error;
	bool allocated;
	unsigned int nplanes;
	VippVideoPlane *planes;
}VippVideoBuffer;

typedef struct SampleDriverVippContext
{
    SampleDriverVippConfig mConfigPara;

    int mMediaDevFd;
    struct media_device_info mMediaDeviceInfo;
    struct list_head mMediaEntityInfoList;  //MediaEntityInfo

    MediaEntityInfo *mpVippMediaEntityInfo;
    struct v4l2_format mV4L2Fmt;
	struct v4l2_input mV4L2Input;
	struct v4l2_streamparm mV4L2StreamParam;
    struct v4l2_requestbuffers mV4L2Rb;
	struct v4l2_buffer mTmpV4L2Vb;

    int mVippVideoBufferCount;
    VippVideoBuffer *mpVippVideoBufferArray;  //VippVideoBuffer, array size is decided by mConfigPara.mV4L2BufNum
    
    int mStoreCounter;
    int mFrameCounter;
    pthread_cond_t  mCondition;
    pthread_mutex_t mLock;
    int mExitFlag;
}SampleDriverVippContext;

SampleDriverVippContext* constructSampleDriverVippContext();
int destructSampleDriverVippContext(SampleDriverVippContext *pContext);

#endif  /* _SAMPLE_DRIVERVIPP_H_ */

