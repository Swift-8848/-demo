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

#ifndef _AOAGC_H_
#define _AOAGC_H_

#include <stdbool.h>

#include <mm_comm_aio.h>
//#include <alsa_interface.h>

typedef struct AOAgc
{
    int mSampleRate;
    int mChnNum;
    int mBitWidth;
    /**
      process input pcm data, AOAgc outputs all processed pcm data. So if pFrm->mpAddr is not enough, AOAgc will realloc
      a new buffer to replace pFrm->mpAddr, and free old buffer.

      @param bDrainFlag
        true: get all processed data and left input pcm data.
        false: get processed data only.

      @return
        0: success, even process zero pcm data, if no exception occur, we think is success.
        -1: fail
    */
    int (*mpAOAgcProcess)(struct AOAgc *pThiz, AUDIO_FRAME_S *pFrm, bool bDrainFlag);

    /**
      clear all inner data, restore to original state.

      @return
        0: success
        -1: fail
    */
    int (*mpAOAgcClearData)(struct AOAgc *pThiz);
    /**
      get agclib inner input pcm data.

      @return
        0: get data info success
        -1: get data info fail.
    */
    int (*mpAOAgcGetInputPcmData)(struct AOAgc *pThiz, char **ppInputPcmData, int *pInputPcmDataLen);
    /**
      update config param.

      @return
        0: success
        -1: fail.
    */
    int (*mpAOAgcUpdateConfig)(struct AOAgc *pThiz, AGC_FLOAT_CONFIG_S *pAgcConfig);
    /**
      delete instance of AOAgc or its derived class.
    */
    void (*mpAOAgcDelete)(struct AOAgc *pThiz);
} AOAgc;

#endif  /* _AOAGC_H_ */

