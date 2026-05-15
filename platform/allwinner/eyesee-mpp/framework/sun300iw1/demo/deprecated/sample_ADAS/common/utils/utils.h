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
#pragma once

#include <sys/types.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>

#undef LOG_TAG
#define LOG_TAG "Utils"

#include "common/app_log.h"

#define SDVCAM_BIN_1   "/mnt/extsd/.sdvcam"
#define SDVCAM_BIN_2   "/usr/bin/sdvcam"

/**********c string utils define***************/
#define CON_2STRING(a, b)       a "" b
#define CON_3STRING(a, b, c)    a "" b "" c

#define DIR_2CAT(base, sub1)   base "/" sub1 "/"
#define DIR_3CAT(base, sub1, sub2)   base "/" sub1 "/" sub2 "/"


/**********file utils define***************/
#define FILE_EXIST(PATH)   (access(PATH, F_OK) == 0)

#define FILE_READABLE(PATH)   (access(PATH, R_OK) == 0)

#define MAX_ONE_FILE_SIZE       (2*1024-200)

/**********dir utils define***************/
int8_t create_dir(const char *dirpath);

int getoneline(const char *path, char *buf, int size);

inline void set_all_fd_cloexec() {
    for (int i = 3; i < getdtablesize(); i++) {
        int flags;
        if ((flags = fcntl(i, F_GETFD)) != -1)
            fcntl(i, F_SETFD, flags | FD_CLOEXEC);
    }
}

uint32_t calc_record_time_by_size(uint32_t bitrate, uint32_t size);
int64_t calc_record_size_by_time(uint32_t bitrate, uint32_t ms);
int get_cmd_result(const char *cmd, char *buf, uint16_t size);
bool verify_bin_md5();

namespace EyeseeLinux {

typedef struct TimeTest
{
    public:
        TimeTest(const char *msg) {
            this->msg_ = strdup(msg);
            gettimeofday(&s_tv, NULL);
        }
        ~TimeTest() {
            gettimeofday(&e_tv, NULL);
            uint64_t diff_usec = (e_tv.tv_sec - s_tv.tv_sec) * 1000000 + (e_tv.tv_usec - s_tv.tv_usec);
            db_msg("%s, spend time: %lld usec", msg_, diff_usec);

            free(msg_);
            msg_ = NULL;
        }
    private:
        char *msg_;
        struct timeval s_tv;
        struct timeval e_tv;
} TimeTest;
}

