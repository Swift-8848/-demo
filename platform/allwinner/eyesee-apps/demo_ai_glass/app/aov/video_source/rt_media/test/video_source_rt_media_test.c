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
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/time.h>
#include <linux/videodev2.h>

#include "debug.h"
#include "video_source.h"

static void *get_frame(void *arg)
{
    unsigned int frame_cnt = 0;
    struct video_source *video_src = (struct video_source *)arg;

    while (1) {
        if (frame_cnt >= 20)
            break;

        struct video_source_frame *frame = video_source_get_frame(video_src);
        if (!frame) {
            usleep(20*1000);
            continue;
        }

        /*char jpeg[128] = {0};
        sprintf(jpeg, "/mnt/UDISK/jpeg/%05d.jpg", frame_cnt);
        FILE *fp = fopen(jpeg, "wb");
        if (fp) {
            fwrite(frame->buf_vir_addr, frame->data_len, 1, fp);
            fclose(fp);
            frame_cnt++;
        } else
            printf("open file %s fail!\n", jpeg);*/

        printf("video src %p get frame addr %p data len %d\n",
            video_src, frame->buf_vir_addr, frame->data_len);
        frame_cnt++;

        video_source_release_frame(video_src, frame);
    }
}

int main(int argc, char *argv[])
{
    struct video_source_base_config base_config;
    struct video_source_extra_config extra_config;
    struct video_source *video_src = NULL, *video_src_dual = NULL;

    video_src = video_source_create(VIDEO_SOURCE_TYPE_RT_MEDIA);
    memset(&extra_config, 0, sizeof(extra_config));
    extra_config.vipp = 0;
    extra_config.bitrate = 10;
    extra_config.input_fmt = VIDEO_SOURCE_PIXFMT_NV21;
    extra_config.output_fmt = VIDEO_SOURCE_PIXFMT_NV21;
    extra_config.dual_stream = 1;
    extra_config.dual_stream_vipp_dev = 4;
    extra_config.dual_stream_bufs = 3;
    video_source_set_extra_config(video_src, &extra_config);
    memset(&base_config, 0, sizeof(base_config));
    base_config.width = 640;
    base_config.height = 360;
    base_config.framerate = 20;
    base_config.format = V4L2_PIX_FMT_MJPEG;
    loge("channel %d start", extra_config.vipp);
    video_source_start(video_src, &base_config);

    video_src_dual = video_source_create(VIDEO_SOURCE_TYPE_RT_MEDIA);
    memset(&extra_config, 0, sizeof(extra_config));
    extra_config.vipp = 1;
    extra_config.bitrate = 10;
    extra_config.input_fmt = VIDEO_SOURCE_PIXFMT_NV21;
    extra_config.output_fmt = VIDEO_SOURCE_PIXFMT_NV21;
    extra_config.dual_stream = 1;
    extra_config.dual_stream_vipp_dev = 5;
    extra_config.dual_stream_bufs = 3;
    video_source_set_extra_config(video_src_dual, &extra_config);
    memset(&base_config, 0, sizeof(base_config));
    base_config.width = 640;
    base_config.height = 360;
    base_config.framerate = 20;
    base_config.format = V4L2_PIX_FMT_MJPEG;
    loge("channel %d start", extra_config.vipp);
    video_source_start(video_src_dual, &base_config);

    pthread_t video_src_trd, video_src_dual_trd;
    pthread_create(&video_src_trd, NULL, get_frame, (void *)video_src);
    pthread_create(&video_src_dual_trd, NULL, get_frame, (void *)video_src_dual);
    pthread_join(video_src_trd, NULL);
    pthread_join(video_src_dual_trd, NULL);

    video_source_stop(video_src);
    video_source_destroy(video_src);
    video_source_stop(video_src_dual);
    video_source_destroy(video_src_dual);

    return 0;
}
