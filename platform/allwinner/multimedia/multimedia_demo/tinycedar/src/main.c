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
#include "tiny_player.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int data_playback(char* url, int loop_cnt)
{
    long total = 0;
    long total1 = 0;
    char num[4] = {0};
    FILE *fp_video = fopen(url, "rb");
    if (fp_video == NULL)
    {
        printf("open [%s] fail!\n", url);
        return -1;
    }
    fseek(fp_video,  0, SEEK_END);
    total = ftell(fp_video);
    fseek(fp_video, 0, SEEK_SET);

    int data_len;
    char *data_buf;
    int play_offset = 0;
    int play_offset1 = 0;
    int play_cnt = 0;
    data_buf = (char *)malloc(1*1024*1024);

    while(1)
    {
        fread(num, 1, 4, fp_video);
        data_len = (num[0] & 0xff) | ((num[1] & 0xff) << 8) | ((num[2] & 0xff) << 16) | ((num[3] & 0xff) << 24);

        log_dbg("data_len:%d, total:%d, ofs:%d\n", data_len, total, play_offset);
        fread(data_buf, 1, data_len, fp_video);
        tiny_player_submit_frame(0, data_buf, data_len, 1, 1);//提交帧数据到解码器

        play_offset = (play_offset + 4 + data_len);

        if(play_offset >= total)
        {
            play_offset = 0;
            fseek(fp_video, 0, SEEK_SET);
            play_cnt++;
            if(play_cnt >= loop_cnt)
                break;
        }
    }
    free(data_buf);
    fclose(fp_video);
    printf("%s exit!\n", __FUNCTION__);
}

int main(int argc, void **argv)
{
    int ret = 0;
    int video_type = 0;
    int fps = 25;
    int loop_cnt = 100;

    fprintf(stderr, "%s start\n", argv[0]);
    if (argc < 2)
    {
        printf("for example: tinycedar /mnt/exUDISK/test.h264 [fps] [loop_cnt]\n");
        return -1;
    }

    if (strstr(argv[1], ".h264") || strstr(argv[1], ".H264"))
    {
        video_type = VIDEO_INPUT_FMT_H264;
    }
    else if (strstr(argv[1], ".h265") || strstr(argv[1], ".H265"))
    {
        video_type = VIDEO_INPUT_FMT_H265;
    }
    if (argc >= 3)
        fps = atoi(argv[2]);
    if (argc == 4)
        loop_cnt = atoi(argv[3]);

    tiny_player_init(1, video_type, VIDEO_OUTPUT_FMT_YV12, 1*1024*1024);
    tiny_player_set_fps(fps);
    tiny_player_set_rotate(TINY_PLAYER_ROTATE_0);//设置旋转角度
    tiny_player_set_src_rect(0, 0, 800, 480); //设置裁剪域，视频流（XXX1.H264）宽高为800*480,裁剪其(0, 0, 800,480)部分数据显示到屏幕上
    tiny_player_start();
    data_playback(argv[1], loop_cnt);//tiny_player_submit_frame 提交两路视频流到解码器
    tiny_player_stop();
    tiny_player_exit();
    printf("%s exit.\n", __FUNCTION__);
    return ret;
}
