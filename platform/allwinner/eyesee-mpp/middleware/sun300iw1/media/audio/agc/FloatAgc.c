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
#define LOG_NDEBUG 0
#define LOG_TAG "FloatAgc"
#include <utils/plat_log.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <SystemBase.h>
#include <mm_comm_aio.h>
#include <media_common_aio.h>

#include <agc_float.h>

#include "FloatAgc.h"

//#define AI_HW_AGC_DEBUG_EN

/**
  create FloatAgc context.

  @param nFrameLen
    unit: byte. audio frame bytes number.
*/
FloatAgcContext* ConstructFloatAgcContext(int nSampleRate, int nChnNum, int nFrameLen, AGC_FLOAT_CONFIG_S *pAgcConfig)
{
    int ret;
    FloatAgcContext *pCtx = NULL;
    alogd("agc_float_to_init param:%f-%f", pAgcConfig->fTargetDb, pAgcConfig->fMaxGainDb);
    if ((pAgcConfig->fTargetDb < -30 || pAgcConfig->fTargetDb > 0)
        || (pAgcConfig->fMaxGainDb < 0 || pAgcConfig->fMaxGainDb > 30))
    {
        aloge("fatal error! agc float init param invalid");
        pCtx = NULL;
    }
    else
    {
        agc_handle *ai_agc_float_hld = func_agc_init(nSampleRate, nChnNum, pAgcConfig->fTargetDb, pAgcConfig->fMaxGainDb);
        if (ai_agc_float_hld == NULL)
        {
            aloge("agc float init failed");
            pCtx = NULL;
        }
        else
        {
            pCtx = (FloatAgcContext*)calloc(1, sizeof(FloatAgcContext));
            if(NULL == pCtx)
            {
                aloge("fatal error! malloc fail");
            }
            pCtx->ai_agc_float_handle = ai_agc_float_hld;
            pCtx->ai_agc_float_tmp_buff = (short *)malloc(nFrameLen);
            if(NULL == pCtx->ai_agc_float_tmp_buff)
            {
                aloge("fatal error! agc_in_ai_error_malloc_tmp_buff_failed:%d", nFrameLen);
            }
//            ret = pthread_mutex_init(&pCtx->mAgcDbGainLock, NULL);
//            if(ret != 0)
//            {
//                aloge("fatal error! pthread mutex init fail:%d", ret);
//            }
        }
    }
    return pCtx;
}
void DestructFloatAgcContext(FloatAgcContext *pCtx)
{
    int ret;
    ret = func_agc_exit((agc_handle *)pCtx->ai_agc_float_handle);
    if(pCtx->ai_agc_float_tmp_buff != NULL)
    {
        free(pCtx->ai_agc_float_tmp_buff);
        pCtx->ai_agc_float_tmp_buff = NULL;
    }
//    ret = pthread_mutex_destroy(&pCtx->mAgcDbGainLock);
//    if(ret != 0)
//    {
//        aloge("fatal error! pthread mutex destroy fail:%d", ret);
//    }

  #ifdef AI_HW_AGC_DEBUG_EN
    if(NULL != pCtx->tmp_pcm_fp_in)
    {
        fclose(pCtx->tmp_pcm_fp_in);
        pCtx->tmp_pcm_fp_in = NULL;
    }
    if(NULL != pCtx->tmp_pcm_fp_out)
    {
        fclose(pCtx->tmp_pcm_fp_out);
        pCtx->tmp_pcm_fp_out = NULL;
    }
  #endif
    free(pCtx);
}

/**
  implement of AgcProcessFuncType.
*/
int FloatAgcProcess(void *cookie, AUDIO_FRAME_S *pFrm)
{
    int ret;
    FloatAgcContext *pCtx = (FloatAgcContext*)cookie;
    //pthread_mutex_lock(&pCtx->mAgcDbGainLock);
    int nBitWidth = map_AUDIO_BIT_WIDTH_E_to_BitWidth(pFrm->mBitwidth);
    int nSampleNum = pFrm->mLen/(nBitWidth/8); //samples in all channels, not alsa frame.
    ret = func_agc_proc(pCtx->ai_agc_float_handle, (short*)pFrm->mpAddr, pCtx->ai_agc_float_tmp_buff, nSampleNum);
    //pthread_mutex_unlock(&pCtx->mAgcDbGainLock);
    if (ret != 0)
    {
        aloge("fatal error! func agc_proc failed");
    }
    else
    {
        memcpy(pFrm->mpAddr, pCtx->ai_agc_float_tmp_buff, pFrm->mLen);
    }
    return 0;
}

/**
  implement of AgcGetInnerDataInfoFuncType.
*/
int FloatAgcGetInnerDataInfo(void *cookie, char **ppCacheProcessedData, int *pCacheProcessedDataLen,
        char **ppLeftOriginData, int *pLeftOriginDataLen)
{
    FloatAgcContext *pCtx = (FloatAgcContext*)cookie;
    *ppCacheProcessedData = NULL;
    *pCacheProcessedDataLen = 0;
    *ppLeftOriginData = NULL;
    *pLeftOriginDataLen = 0;
    return 0;
}

