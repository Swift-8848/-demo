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
#ifndef __UAC_AGC__
#define __UAC_AGC__

#include <stdio.h>
#include <stdbool.h>

#include "./media/LIBRARY/agc_lib/include/agc_lib.h"

typedef struct UAC_AGC_FRAME_S
{
    unsigned int mSamplerate;   /* sample rate, extended for ai&ao*/
    unsigned int mBitwidth;     /*audio frame bitwidth*/
    //unsigned int mSoundmode;    /*audio frame momo or stereo mode, used by ai&ao,adec*/
    void                *mpAddr;
    unsigned long long  mTimeStamp;                /*audio frame timestamp, unit:us*/
    unsigned int        mSeq;                      /*audio frame seq*/
    unsigned int        mLen;                      /*data lenth per channel in frame*/
    unsigned int        mId;
} UAC_AGC_FRAME_S;

typedef struct WebRtcAgcContext
{
    void *agcInst; //WebRtcAgc handle
    WebRtcAgc_config_t agcConfig;
    short *inBuff;                       // buffer used as internal buffer to store near data for conjunction.
    unsigned int inBuffLen;             // the length of the near buffer, normally is 2 x chunkbytesize.
    unsigned int inBuffDataRemainLen; // the length of the valid data that stored in near buffer.
    short *outBuff;                        // buffer used as internal buffer to store aec produced data for conjunction.
    unsigned int outBuffLen;              // the length of the out buffer, normally is 2 x chunkbytesize.
    unsigned int outBuffDataRemainLen;  // the length of the valid data that stored in out buffer.

    //for debug
    FILE *tmp_pcm_fp_in;
    int tmp_pcm_in_size;
    FILE *tmp_pcm_fp_out;
    int tmp_pcm_out_size;
}WebRtcAgcContext;
WebRtcAgcContext* ConstructWebRtcAgcContext(int nSampleRate, int nChnNum, int nFrameLen, float target_db, float max_gain_db);
void DestructWebRtcAgcContext(WebRtcAgcContext *pCtx);
int WebRtcAgcProcess(void *cookie, UAC_AGC_FRAME_S *pFrm);
int WebRtcAgcGetInnerDataInfo(void *cookie, char **ppCacheProcessedData, int *pCacheProcessedDataLen,
    char **ppLeftOriginData, int *pLeftOriginDataLen);

#endif  /* _WEBRTCAGC_H_ */

