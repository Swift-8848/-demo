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
/*********************************************************************/
//文件名: agc_float.h
//文件说明: agc算法头文件
//作者:
//生成日期: 2021-03-17
/*********************************************************************/
#ifndef _AGC_FLOAT_H_

#define _AGC_FLOAT_H_

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct
{
    int   i_sample_rate;
    int   i_channel;

    float f_attack_time;
    float f_release_time;

    float f_gs_pre[2];//2ch
    int siFirstEnter[2];

    float f_target_db;
    float f_max_gain_db;

    float x0;
    float y0;
    float x1;
    float y1;

    float r0;
    float r1;

    float f_attack;
    float f_release;
}agc_handle;


agc_handle *  func_agc_init(int i_sample_rate,
                            int     i_channel,
                            float   f_target_db,
                            float   f_max_gain_db);


int func_agc_proc(agc_handle *agc_handle_,
                    short *ps_pcm_In,
                    short *ps_pcm_out,
                    int ilen);


int func_agc_set_target_db(agc_handle *agc_handle_, float f_target_db);


int func_agc_set_maxgain_db(agc_handle *agc_handle_, float f_maxgain_db);


int func_agc_exit(agc_handle * agc_handle_);

#endif

