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

#include <bcast.h>

static bcast_param_t g_bcast_param = {
    .key_bytes = {
        'a', 'b', 'c', 'd', 'a', 'b', 'c', 'd', 
        'a', 'b', 'c', 'd', 'a', 'b', 'c', 'd'},
    .random_bytes = {
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x77, 0x69, 0x63, 0x65, 0x64},
    .key_bytes_qqcon = {
        'a', 'a', '6', 'b', 'c', '5', '1', '4', 
        '-', '6', 'e', '7', '2', '-', '4', 'a'},
    .random_bytes_qqcon = {
        0x00, 0x00, 0x00, 0x00, 0x71, 0x71, 0x63, 0x6f, 
        0x6e, 0x6e, 0x65, 0x63, 0x74},
};

static bcast_result_t g_bcast_result;

void bcast_get_param(void* p) {
    memcpy(p, (void*) &g_bcast_param, sizeof(g_bcast_param));
}

void bcast_set_result(const void* p) {
    memcpy((void*) &g_bcast_result, p, sizeof(g_bcast_result));
}

int bcast_set_key(const char* key) {
    int len = sizeof(g_bcast_param.key_bytes);
    if (len > strlen(key))
        len = strlen(key);
    memcpy(g_bcast_param.key_bytes, key, len);

    return 0;
}

int bcast_set_key_qqcon(const char* key) {
    int len = sizeof(g_bcast_param.key_bytes_qqcon);
    if (len > strlen(key))
        len = strlen(key);
    memcpy(g_bcast_param.key_bytes_qqcon, key, len);

    return 0;
}

int bcast_get_sender_ip(char buff[], int buff_len) {
    char ip_text[16];
    bcast_result_t* r = &g_bcast_result;

    if (g_bcast_result.es_result.state != EASY_SETUP_STATE_DONE) {
        LOGE("easy setup data unavailable\n");
        return -1;
    }

    if (r->host_ip_address.version != 4) {
        return -1;
    }

    int ip = r->host_ip_address.ip.v4;
    snprintf(ip_text, sizeof(ip_text), "%d.%d.%d.%d",
            (ip>>24)&0xff,
            (ip>>16)&0xff,
            (ip>>8)&0xff,
            (ip>>0)&0xff);
    ip_text[16-1] = 0;

    if ((size_t) buff_len < strlen(ip_text)+1) {
        LOGE("insufficient buffer provided: %d < %d\n", buff_len, strlen(ip_text)+1);
        return -1;
    }

    strcpy(buff, ip_text);

    return 0;
}

int bcast_get_sender_port(uint16* port) {
    if (g_bcast_result.es_result.state != EASY_SETUP_STATE_DONE) {
        LOGE("easy setup data unavailable\n");
        return -1;
    }

    *port = g_bcast_result.host_port;

    return 0;
}
