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
#include <stdlib.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <string.h>
#include <signal.h>
#include <signal.h>
#include <time.h>
#include <linux/fb.h>
#include <linux/kernel.h>
#include <errno.h>
#include <sys/ioctl.h>
#if USE_BSP_DRIVER
#include <stdbool.h>
#include <sunxi-g2d.h>
#else
#include "include/g2d_driver_enh.h"
#endif
#include <ion_mem_alloc.h>

#define RGB_IMAGE_NAME "/mnt/UDISK/c1080_good.rgb"
#define NV12_IMAGE_NAME "/mnt/UDISK/bike_1280x720_220.bin"
#define Y8_IMAGE_NAME "/mnt/UDISK/en_dmabuf_bike_1280x720_220_Y8.bin"

#define FRAME_TO_BE_PROCESS 16
/*4 rgb convert 6 yuv420 convert 6 Y8 convert*/
unsigned int out_width[FRAME_TO_BE_PROCESS] = {
    192,  156,  108,  320,
    1280, 1920, 2048, 720, 800, 480,
    447,  960, 241, 320, 1920, 1439};
unsigned int out_height[FRAME_TO_BE_PROCESS] = {
    108,  87,  70,   217,
    800, 1080, 2048, 480, 480,  240,
    213, 640, 840,  240, 1080, 777};

struct test_info_t
{
    struct mixer_para info[FRAME_TO_BE_PROCESS];
    int g2d_fd;
    struct SunxiMemOpsS *pMemops;
    char dst_image_name[FRAME_TO_BE_PROCESS][100];
    char src_image_name[FRAME_TO_BE_PROCESS][100];
    FILE *src_fp;
    FILE *dst_fp[FRAME_TO_BE_PROCESS];
    void *src_addr[FRAME_TO_BE_PROCESS];
    void *dst_addr[FRAME_TO_BE_PROCESS];
    int out_size[FRAME_TO_BE_PROCESS];
    int in_size[FRAME_TO_BE_PROCESS];
};


struct test_info_t test_info;

/* Signal handler */
static void terminate(int sig_no)
{
    int val[6];
    memset(val,0,sizeof(val));
    printf("Got signal %d, exiting ...\n", sig_no);
    if(test_info.g2d_fd == -1)
    {
        printf("EXIT:");
        exit(1);
    }

    close(test_info.g2d_fd);
    printf("EXIT:");
    exit(1);
}

int parse_cmdline(int argc, char **argv, struct test_info_t *p)
{
    int err = 0;
    int i = 0;
    int b = 0;

    while (i < argc) {
        printf("%s ", argv[i]);
        i++;
    }
    printf("\n");

    i = 0;
    while(i < argc) {
        if ( ! strcmp(argv[i], "-src_rgb_file")) {
            if (argc > i+1) {
                i++;
                for (b = 0; b < 4; b++) {
                    p->src_image_name[b][0] = '\0';
                    sprintf(p->src_image_name[b], "%s", argv[i]);
                }
                printf("src_rgb_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-dst_rgb_file")) {
            if (argc > i+1) {
                i++;
                for (b = 0; b < 4; b++) {
                p->dst_image_name[b][0] = '\0';
                sprintf(p->dst_image_name[b], "%s", argv[i]);
                }
                printf("dst_rgb_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-src_nv12_file")) {
            if (argc > i+1) {
                i++;
                for (b = 4; b < 10; b++) {
                    p->src_image_name[b][0] = '\0';
                    sprintf(p->src_image_name[b], "%s", argv[i]);
                }
                printf("src_nv12_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-dst_nv12_file")) {
            if (argc > i+1) {
                i++;
                for (b = 4; b < 10; b++) {
                p->dst_image_name[b][0] = '\0';
                sprintf(p->dst_image_name[b], "%s", argv[i]);
                }
                printf("dst_nv12_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-src_y8_file")) {
            if (argc > i+1) {
                i++;
                for (b = 10; b < 16; b++) {
                    p->src_image_name[b][0] = '\0';
                    sprintf(p->src_image_name[b], "%s", argv[i]);
                }
                printf("src_y8_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-dst_y8_file")) {
            if (argc > i+1) {
                i++;
                for (b = 10; b < 16; b++) {
                p->dst_image_name[b][0] = '\0';
                sprintf(p->dst_image_name[b], "%s", argv[i]);
                }
                printf("dst_y8_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        i++;
    }

    if(err > 0) {
        printf("example : ./g2d_mixer_task -src_rgb_file /mnt/UDISK/c1080_good.rgb -dst_rgb_file /mnt/UDISK \n");
        return -1;
    } else
         return 0;
}

static void install_sig_handler(void)
{
    signal(SIGBUS, terminate);
    signal(SIGFPE, terminate);
    signal(SIGHUP, terminate);
    signal(SIGILL, terminate);
    signal(SIGINT, terminate);
    signal(SIGIOT, terminate);
    signal(SIGPIPE, terminate);
    signal(SIGQUIT, terminate);
    signal(SIGSEGV, terminate);
    signal(SIGSYS, terminate);
    signal(SIGTERM, terminate);
    signal(SIGTRAP, terminate);
    signal(SIGUSR1, terminate);
    signal(SIGUSR2, terminate);
}


int ion_memory_request(void **vir_addr, unsigned int mem_size)
{
    int fd = -1, ret = 0;
    test_info.pMemops = GetMemAdapterOpsS();
    ret = SunxiMemOpen(test_info.pMemops);
    if (ret < 0) {
        printf("%s(%d): ION Open failed\n", __func__, __LINE__);
        return ret;
    }

    *vir_addr = SunxiMemPalloc(test_info.pMemops, mem_size);
    if (*vir_addr == NULL) {
        printf("%s(%d): ION Malloc failed\n", __func__, __LINE__);
        return -1;
    }

    fd = SunxiMemGetBufferFd(test_info.pMemops, *vir_addr);
    if (fd < 0) {
        printf("%s(%d): ION get dmabuf-fd failed\n", __func__, __LINE__);
        return -1;
    }
    printf("%s(%d): ION_IOC_ALLOC succes, dmabuf-fd = %d, size = %d\n",
                __func__, __LINE__, fd, mem_size);

    return fd;
}

void ion_memory_release(void *virt_addr)
{
    SunxiMemPfree(test_info.pMemops, virt_addr);
    SunxiMemClose(test_info.pMemops);
}

void ion_flush_cache(void *virt_addr, unsigned int mem_size)
{
    printf("IonFlushCache!\n");
    SunxiMemFlushCache(test_info.pMemops, virt_addr, mem_size);
}

int main(int argc, char **argv)
{
    unsigned long arg[6];
    int i, rv;
    int ret = -1;
    int src_fd = 0, dst_fd = 0;
    char dst_file_name[100];
    int real_frame = FRAME_TO_BE_PROCESS;

    install_sig_handler();
    memset(&test_info, 0, sizeof(struct test_info_t));

    rv = parse_cmdline(argc, argv, &test_info);
    if(rv < 0) {
        printf("parse_command fail");
        return -1;
    }

    if((test_info.g2d_fd = open("/dev/g2d",O_RDWR)) == -1) {
        printf("open g2d device fail!\n");
        return -1;
    }

    /* we will scaler 1 image to 5 different resolution image
     * source image is same image*/
    test_info.info[0].flag_h = G2D_BLT_NONE_H;
    test_info.info[0].op_flag = OP_BITBLT;
    test_info.info[0].src_image_h.bbuff = 1;
    test_info.info[0].src_image_h.format = G2D_FORMAT_RGB888;
    test_info.info[0].src_image_h.width = 1920;
    test_info.info[0].src_image_h.height = 1080;
    test_info.info[0].src_image_h.clip_rect.x = 0;
    test_info.info[0].src_image_h.clip_rect.y = 0;
    test_info.info[0].src_image_h.clip_rect.w = 1920;
    test_info.info[0].src_image_h.clip_rect.h = 1080;
    test_info.info[0].src_image_h.color = 0xee8899;
    test_info.info[0].src_image_h.mode = G2D_PIXEL_ALPHA;
    test_info.info[0].src_image_h.alpha = 0xaa;
    test_info.info[0].src_image_h.align[0] = 0;
    test_info.info[0].src_image_h.align[1] = 0;
    test_info.info[0].src_image_h.align[2] = 0;

    test_info.info[0].dst_image_h.bbuff = 1;
    test_info.info[0].dst_image_h.format = G2D_FORMAT_RGB888;
    test_info.info[0].dst_image_h.width = 800;
    test_info.info[0].dst_image_h.height = 480;
    test_info.info[0].dst_image_h.clip_rect.x = 0;
    test_info.info[0].dst_image_h.clip_rect.y = 0;
    test_info.info[0].dst_image_h.clip_rect.w = 1920;
    test_info.info[0].dst_image_h.clip_rect.h = 1080;
    test_info.info[0].dst_image_h.color = 0xee8899;
    test_info.info[0].dst_image_h.mode = G2D_PIXEL_ALPHA;
    test_info.info[0].dst_image_h.alpha = 255;
    test_info.info[0].dst_image_h.align[0] = 0;
    test_info.info[0].dst_image_h.align[1] = 0;
    test_info.info[0].dst_image_h.align[2] = 0;

    for (i = 0; i < FRAME_TO_BE_PROCESS; ++i) {
        memcpy(&test_info.info[i], &test_info.info[0],
               sizeof(struct mixer_para));
        test_info.info[i].dst_image_h.width = out_width[i];
        test_info.info[i].dst_image_h.height = out_height[i];
        test_info.info[i].dst_image_h.clip_rect.w = out_width[i];
        test_info.info[i].dst_image_h.clip_rect.h = out_height[i];
        if (i < 4) {
            test_info.out_size[i] = test_info.info[i].dst_image_h.width * test_info.info[i].dst_image_h.height * 3;
            test_info.info[i].src_image_h.format = G2D_FORMAT_BGR888;
            test_info.info[i].src_image_h.width = 1920;
            test_info.info[i].src_image_h.height = 1080;
            test_info.info[i].src_image_h.clip_rect.w = 1920;
            test_info.info[i].src_image_h.clip_rect.h = 1080;
            test_info.in_size[i] = 1920*1080*3;
            //snprintf(test_info.src_image_name[i], 100,"%s",RGB_IMAGE_NAME);
        } else if (i < 10) {
            test_info.out_size[i] = test_info.info[i].dst_image_h.width * test_info.info[i].dst_image_h.height * 2;
            test_info.info[i].src_image_h.format = G2D_FORMAT_YUV420UVC_U1V1U0V0;
            test_info.info[i].src_image_h.width = 1280;
            test_info.info[i].src_image_h.height = 720;
            test_info.info[i].src_image_h.clip_rect.w = 1280;
            test_info.info[i].src_image_h.clip_rect.h = 720;
            test_info.in_size[i] = 1280*720*2;
            //snprintf(test_info.src_image_name[i], 100,"%s",NV12_IMAGE_NAME);
        } else {
            test_info.out_size[i] = test_info.info[i].dst_image_h.width * test_info.info[i].dst_image_h.height;
            test_info.info[i].src_image_h.format = G2D_FORMAT_Y8;
            test_info.info[i].src_image_h.width = 1280;
            test_info.info[i].src_image_h.height = 720;
            test_info.info[i].src_image_h.clip_rect.w = 1280;
            test_info.info[i].src_image_h.clip_rect.h = 720;
            test_info.in_size[i] = 1280*720;
            //snprintf(test_info.src_image_name[i], 100,"%s",Y8_IMAGE_NAME);
        }
        dst_fd = ion_memory_request(&test_info.dst_addr[i], test_info.out_size[i]);
        if (dst_fd < 0) {
            real_frame = i;
            break;
        }
        test_info.info[i].dst_image_h.fd = dst_fd;
        test_info.info[i].dst_image_h.format = test_info.info[i].src_image_h.format;

        src_fd = ion_memory_request(&test_info.src_addr[i], test_info.in_size[i]);
        if (src_fd < 0) {
            real_frame = i;
            ion_memory_release(test_info.dst_addr[i]);
            break;
        }
        if((test_info.src_fp = fopen(test_info.src_image_name[i], "r")) == NULL) {
            printf("open file %s fail. \n", test_info.src_image_name[i]);
            real_frame = i;
            ion_memory_release(test_info.dst_addr[i]);
            ion_memory_release(test_info.src_addr[i]);
            break;
        } else {
            printf("open file %s ok. \n", test_info.src_image_name[i]);
        }
        fread(test_info.src_addr[i], test_info.in_size[i], 1, test_info.src_fp);
        fclose(test_info.src_fp);

        ion_flush_cache(test_info.src_addr[i], test_info.in_size[i]);
        test_info.info[i].src_image_h.fd = src_fd;
    }

    arg[0] = (unsigned long)test_info.info;
    arg[1] = real_frame;
    if (ioctl(test_info.g2d_fd, G2D_CMD_MIXER_TASK, (arg)) < 0) {
        printf("[%d][%s][%s]G2D_CMD_MIXER_TASK failure!\n", __LINE__,
               __FILE__, __FUNCTION__);
        goto out;
    }
    printf("[%d][%s][%s]G2D_CMD_MIXER_TASK SUCCESSFULL!\n", __LINE__,
           __FILE__, __FUNCTION__);

    printf("save result data to file\n");
    char sufix[40] = {0};
    for (i = 0; i < real_frame; ++i) {
        if (i < 4) {
            snprintf(sufix, 40, "rgb888");
        } else if (i < 10) {
            snprintf(sufix, 40, "nv12");
        } else {
            snprintf(sufix, 40, "y8");
        }

        snprintf(dst_file_name, 100,
             "%s/frame%d_%dx%d_to_%dx%d.%s", test_info.dst_image_name[i], i,
             test_info.info[i].src_image_h.width,
             test_info.info[i].src_image_h.height,
             test_info.info[i].dst_image_h.width,
             test_info.info[i].dst_image_h.height, sufix);
        if((test_info.dst_fp[i] = fopen(dst_file_name, "wb+")) == NULL) {
            printf("open file %s fail.\n",  dst_file_name);
            break;
        } else {
            ion_flush_cache(test_info.dst_addr[i], test_info.out_size[i]);
            ret = fwrite(test_info.dst_addr[i],
                     test_info.out_size[i], 1, test_info.dst_fp[i]);
            printf("Frame %d saved\n", i);
            fclose(test_info.dst_fp[i]);
        }

    }

out:
    for (i = 0; i < real_frame; ++i) {
        ion_memory_release(test_info.dst_addr[i]);
    }
    for (i = 0; i < real_frame; ++i) {
        ion_memory_release(test_info.src_addr[i]);
    }
    close(test_info.g2d_fd);
    return ret;
}
