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

struct test_info_t
{
    int g2d_fd;
    struct SunxiMemOpsS *pMemops;
    g2d_blt_h info;
    char filename[2][64];
    FILE *fp[2];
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

    while (i < argc) {
        printf("%s ", argv[i]);
        i++;
    }
    printf("\n");

    i = 0;
    while(i < argc) {
        if ( ! strcmp(argv[i], "-flag")) {
            if (argc > i+1) {
                i+=1;
                p->info.flag_h = atoi(argv[i]);
            }
        }

        if ( ! strcmp(argv[i], "-in_fb")) {
            if (argc > i+4) {
                i++;
                p->info.src_image_h.format = atoi(argv[i]);
                i++;
                p->info.src_image_h.width = atoi(argv[i]);
                i++;
                p->info.src_image_h.height = atoi(argv[i]);
            }    else {
                printf("-in_fb para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-out_fb")) {
            if (argc > i+4) {
                i++;
                p->info.dst_image_h.format = atoi(argv[i]);
                i++;
                p->info.dst_image_h.width = atoi(argv[i]);
                i++;
                p->info.dst_image_h.height = atoi(argv[i]);
            }    else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_rect")) {
            if (argc > i + 4) {
                i++;
                p->info.src_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->info.src_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->info.src_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->info.src_image_h.clip_rect.h = atoi(argv[i]);
            } else {
                printf("-src_rect para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-dst_rect")) {
            if (argc > i + 4) {
                i++;
                p->info.dst_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->info.dst_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->info.dst_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->info.dst_image_h.clip_rect.h = atoi(argv[i]);
            } else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-src_file")) {
            if (argc > i+1) {
                i++;
                p->filename[0][0] = '\0';
                sprintf(p->filename[0], "%s", argv[i]);
                printf("src_file = %s\n", argv[i]);
            }    else {
                printf("no src file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-dst_file")) {
            if (argc > i+1) {
                i++;
                p->filename[1][0] = '\0';
                sprintf(p->filename[1], "%s", argv[i]);
                printf("dst_file = %s\n", argv[i]);
            }    else {
                printf("no dst file described!!\n");
                err ++;
            }
        }

		if ( ! strcmp(argv[i], "-in_gamut")) {
            if (argc > i+1) {
                i++;
                p->info.src_image_h.gamut = atoi(argv[i]);
            }    else {
                printf("-in_gamut para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-out_gamut")) {
            if (argc > i+1) {
                i++;
                p->info.dst_image_h.gamut = atoi(argv[i]);
            }    else {
                printf("-out_gamut para err!\n\n");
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
    int rv;
    int ret = -1;
    int src_fd = 0, dst_fd = 0;
    int in_size, out_size;
    char dst_file_name[100];
    void *src_addr = NULL, *dst_addr = NULL;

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

    in_size = test_info.info.src_image_h.width * test_info.info.src_image_h.height * 4;
    out_size = test_info.info.dst_image_h.width * test_info.info.dst_image_h.height * 4;
    printf("in_size:%d, out_size=%d\n", in_size, out_size);

    /* alloc mem */
    src_fd = ion_memory_request(&src_addr, in_size);
    printf("+++src_fd = %d\n", src_fd);
    if (src_fd < 0) {
         printf("ion_memory_request src fd failed!\n");
        close(test_info.g2d_fd);
        return -1;
    }

    if((test_info.fp[0] = fopen(test_info.filename[0], "r")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[0]);
        ret = -1;
        goto out1;
    } else {
        printf("open file %s ok. \n", test_info.filename[0]);
    }

    fread(src_addr, in_size, 1, test_info.fp[0]);

	/* test image byte order in mem */
	/*
	unsigned int src_img_data;
	memcpy((void *)&src_img_data, src_addr, 4);

	printf("===src_img_data = %x=====\n", src_img_data);
	*/

    fclose(test_info.fp[0]);
    ion_flush_cache(src_addr, in_size);
    test_info.info.src_image_h.fd = src_fd;

    dst_fd = ion_memory_request(&dst_addr, out_size);
    printf("+++dst_fd = %d\n", dst_fd);
    if (dst_fd < 0) {
        printf("ion_memory_request dst fd failed!\n");
        goto out1;
    }
    test_info.info.dst_image_h.fd = dst_fd;

    test_info.info.src_image_h.bbuff = 1;
    test_info.info.src_image_h.align[0] = 0;
    test_info.info.src_image_h.align[1] = 0;
    test_info.info.src_image_h.align[2] = 0;

    test_info.info.dst_image_h.bbuff = 1;
    test_info.info.dst_image_h.align[0] = 0;
    test_info.info.dst_image_h.align[1] = 0;
    test_info.info.dst_image_h.align[2] = 0;

	printf("src:format=0x%x, image_w=%d, image_h=%d, rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
            test_info.info.src_image_h.format,
			test_info.info.src_image_h.width,
            test_info.info.src_image_h.height,
			test_info.info.src_image_h.clip_rect.x,
            test_info.info.src_image_h.clip_rect.y,
            test_info.info.src_image_h.clip_rect.w,
            test_info.info.src_image_h.clip_rect.h,
            test_info.info.src_image_h.align[0]);

    printf("dst:format=0x%x, image_w=%d, image_h=%d, rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
            test_info.info.dst_image_h.format,
            test_info.info.dst_image_h.width,
            test_info.info.dst_image_h.height,
            test_info.info.dst_image_h.clip_rect.x,
            test_info.info.dst_image_h.clip_rect.y,
            test_info.info.dst_image_h.clip_rect.w,
            test_info.info.dst_image_h.clip_rect.h,
            test_info.info.dst_image_h.align[0]);

    sleep(1);
    arg[0] = (unsigned long)(&test_info.info);
    // arg[1] = 1;
    if (ioctl(test_info.g2d_fd, G2D_CMD_BITBLT_H, (unsigned long)(&test_info.info)) < 0) {
        printf("[%d][%s][%s]G2D_CMD_MIXER_TASK failure!\n", __LINE__,
               __FILE__, __FUNCTION__);
        goto out2;
    }
    printf("[%d][%s][%s]G2D_CMD_MIXER_TASK SUCCESSFULL!\n", __LINE__,
           __FILE__, __FUNCTION__);

    printf("save result data to file\n");

	/* test image byte order in mem */
	/*
	unsigned int dst_img_data;
	memcpy((void *)&dst_img_data, dst_addr, 4);

	printf("===img_data = %x=====\n", dst_img_data);
	*/

    if((test_info.fp[1] = fopen(test_info.filename[1], "wb+")) == NULL) {
        printf("open file %s fail.\n",  dst_file_name);
        ret = -1;
        goto out2;
    } else {
        ion_flush_cache(dst_addr, out_size);
        ret = fwrite(dst_addr,
                 out_size, 1, test_info.fp[1]);
        printf("Frame saved\n");
        fclose(test_info.fp[1]);
    }


out2:
    ion_memory_release(dst_addr);
out1:
    ion_memory_release(src_addr);
    close(test_info.g2d_fd);
    return ret;
}
