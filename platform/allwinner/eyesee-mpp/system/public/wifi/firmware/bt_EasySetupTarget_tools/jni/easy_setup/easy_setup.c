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
#include "easy_setup.h"

#include "bcast.h"
#include "neeze.h"
#include "akiss.h"
#include "changhong.h"
#include "jingdong.h"
#include "jd.h"
#include "xiaoyi.h"

extern uint16 g_protocol_mask;

void easy_setup_enable_bcast() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_BCAST);
}

void easy_setup_enable_neeze() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_NEEZE);
}

void easy_setup_enable_akiss() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_AKISS);
}

void easy_setup_enable_changhong() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_CHANGHONG);
}

void easy_setup_enable_jingdong() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_JINGDONG);
}

void easy_setup_enable_xiaoyi() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_XIAOYI);
}

void easy_setup_enable_jd() {
    g_protocol_mask |= (1<<EASY_SETUP_PROTO_JD);
}

void easy_setup_enable_protocols(uint16 proto_mask) {
    g_protocol_mask |= proto_mask;
}

void easy_setup_get_param(uint16 proto_mask, tlv_t** pptr) {
    tlv_t* t = *pptr;
    int i=0; 
    for (i=0; i<EASY_SETUP_PROTO_MAX; i++) {
        if (proto_mask & (1<<i)) {
            t->type = i;

            if (i==EASY_SETUP_PROTO_BCAST) {
                t->length = sizeof(bcast_param_t);
                bcast_get_param(t->value);
            } else if (i==EASY_SETUP_PROTO_NEEZE) {
                t->length = sizeof(neeze_param_t);
                neeze_get_param(t->value);
            } else if (i==EASY_SETUP_PROTO_AKISS) {
                t->length = sizeof(akiss_param_t);
                akiss_get_param(t->value);
            } else if (i==EASY_SETUP_PROTO_JINGDONG) {
                t->length = sizeof(jingdong_param_t);
                //jingdong_get_param(t->value);
            } else if (i==EASY_SETUP_PROTO_JD) {
                t->length = sizeof(jd_param_t);
                //jd_get_param(t->value);
            } else {
                t->length = 0;
            }

            t = (tlv_t*) (t->value + t->length);
        }
    }

    *pptr = t;
}

void easy_setup_set_result(uint8 protocol, void* p) {
    if (protocol == EASY_SETUP_PROTO_BCAST) {
        bcast_set_result(p);
    } else if (protocol == EASY_SETUP_PROTO_NEEZE) {
        neeze_set_result(p);
    } else if (protocol == EASY_SETUP_PROTO_AKISS) {
        akiss_set_result(p);
    } else if (protocol == EASY_SETUP_PROTO_CHANGHONG) {
        changhong_set_result(p);
    } else if (protocol == EASY_SETUP_PROTO_JINGDONG) {
        //jingdong_set_result(p);
    } else if (protocol == EASY_SETUP_PROTO_JD) {
        //jd_set_result(p);
    } else if (protocol == EASY_SETUP_PROTO_XIAOYI) {
        //xiaoyi_set_result(p);
    } else {
        ;// nothing done
    }
}
