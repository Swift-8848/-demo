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
#include <sys/ioctl.h>
#include <errno.h>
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
    g2d_bld info;
    char filename[3][64];
    FILE *fp[3];
};

struct test_info_t test_info;

/* Signal handler */
static void terminate(int sig_no)
{
    int val[6];
    memset(val,0,sizeof(val));
    printf("Got signal %d, exiting ...\n", sig_no);
    if(test_info.g2d_fd == -1) {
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

    while(i<argc) {
        printf("%s ",argv[i]);
        i++;
    }
    printf("\n");

    i = 0;
    while(i < argc) {
        if ( ! strcmp(argv[i], "-flag")) {
            if (argc > i+1) {
                i+=1;
                p->info.bld_cmd = atoi(argv[i]);
            }
        }

        if (!strcmp(argv[i], "-out_fb")) {
            if (argc > i + 3) {
                i++;
                p->info.dst_image.format = atoi(argv[i]);
                i++;
                p->info.dst_image.width = atoi(argv[i]);
                i++;
                p->info.dst_image.height = atoi(argv[i]);
            } else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-dst_rect")) {
            if (argc > i + 4) {
                i++;
                p->info.dst_image.clip_rect.x = atoi(argv[i]);
                i++;
                p->info.dst_image.clip_rect.y = atoi(argv[i]);
                i++;
                p->info.dst_image.clip_rect.w = atoi(argv[i]);
                i++;
                p->info.dst_image.clip_rect.h = atoi(argv[i]);
            } else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-in_fb")) {
            if (argc > i + 3) {
                i++;
                p->info.src_image[0].format = atoi(argv[i]);
                i++;
                p->info.src_image[0].width = atoi(argv[i]);
                i++;
                p->info.src_image[0].height = atoi(argv[i]);
            } else {
                printf("-in_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_rect")) {
            if (argc > i + 4) {
                i++;
                p->info.src_image[0].clip_rect.x = atoi(argv[i]);
                i++;
                p->info.src_image[0].clip_rect.y = atoi(argv[i]);
                i++;
                p->info.src_image[0].clip_rect.w = atoi(argv[i]);
                i++;
                p->info.src_image[0].clip_rect.h = atoi(argv[i]);
            } else {
                printf("-src_rect para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_coor")) {
            if (argc > i + 2) {
                i++;
                p->info.src_image[0].coor.x = atoi(argv[i]);
                i++;
                p->info.src_image[0].coor.y = atoi(argv[i]);
            } else {
                printf("-src_coor para err!\n\n");
                err ++;
            }
        }
        if (!strcmp(argv[i], "-src_resize")) {
            if (argc > i + 2) {
                i++;
                p->info.src_image[0].resize.w = atoi(argv[i]);
                i++;
                p->info.src_image[0].resize.h = atoi(argv[i]);
            } else {
                printf("-src_resize para err!\n\n");
                err ++;
            }
        }


        if (!strcmp(argv[i], "-src_file")) {
            if (argc > i+1) {
                i++;
                p->filename[0][0] = '\0';
                sprintf(p->filename[0], "%s", argv[i]);
                printf("src_file=%s\n", argv[i]);
            } else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-in_fb2")) {
            if (argc > i + 3) {
                i++;
                p->info.src_image[1].format = atoi(argv[i]);
                i++;
                p->info.src_image[1].width = atoi(argv[i]);
                i++;
                p->info.src_image[1].height = atoi(argv[i]);
            } else {
                printf("-in_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_rect2")) {
            if (argc > i + 4) {
                i++;
                p->info.src_image[1].clip_rect.x = atoi(argv[i]);
                i++;
                p->info.src_image[1].clip_rect.y = atoi(argv[i]);
                i++;
                p->info.src_image[1].clip_rect.w = atoi(argv[i]);
                i++;
                p->info.src_image[1].clip_rect.h = atoi(argv[i]);
            } else {
                printf("-src_rect para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_coor2")) {
            if (argc > i + 2) {
                i++;
                p->info.src_image[1].coor.x = atoi(argv[i]);
                i++;
                p->info.src_image[1].coor.y = atoi(argv[i]);
            } else {
                printf("-src_coor para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_file2")) {
            if (argc > i+1) {
                i++;
                p->filename[1][0] = '\0';
                sprintf(p->filename[1], "%s", argv[i]);
                printf("src_file2 = %s\n", argv[i]);
            } else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-dst_file")) {
            if (argc > i+1) {
                i++;
                p->filename[2][0] = '\0';
                sprintf(p->filename[2], "%s", argv[i]);
                printf("dst_file=%s\n", argv[i]);
            } else {
                printf("no file described!!\n");
                err++;
            }
        }

        if (!strcmp(argv[i], "-alpha_mode")) {
            if (argc > i+1) {
                i+=1;
                p->info.src_image[0].mode = atoi(argv[i]);
                p->info.src_image[1].mode = G2D_GLOBAL_ALPHA;
                p->info.dst_image.mode = G2D_GLOBAL_ALPHA;
            }
        }

        if (!strcmp(argv[i], "-alpha")) {
            if (argc > i+1) {
                i+=1;
                p->info.src_image[0].alpha = atoi(argv[i]);
                p->info.src_image[1].alpha = 0x50;
                p->info.dst_image.alpha = 0xff;
            }
        }
        i++;
    }

    if(err > 0) {
        printf("example : --------\n");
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
    int rv;
    int ret;
    int in_size, in_size2, out_size;
    int src_fd, src_fd2, dst_fd;
    void *src_addr = NULL, *src_addr2 = NULL;
    void *dst_addr = NULL;

    install_sig_handler();
    memset(&test_info, 0, sizeof(struct test_info_t));
    rv = parse_cmdline(argc,argv, &test_info);
    if(rv < 0) {
        printf("parse_command fail");
        return -1;
    }

    if((test_info.g2d_fd = open("/dev/g2d",O_RDWR)) == -1) {
        printf("open g2d device fail!\n");
        return -1;
    }

    in_size = test_info.info.src_image[0].width * test_info.info.src_image[0].height * 4;
    in_size2 = test_info.info.src_image[1].width * test_info.info.src_image[1].height * 4;
    out_size = test_info.info.dst_image.width * test_info.info.dst_image.height * 4;
    printf("in_size = %d, size2 = %d, out_size=%d\n", in_size, in_size2, out_size);

    src_fd = ion_memory_request(&src_addr, in_size);
    if(src_fd < 0) {
        printf("request src_mem failed! \n");
        close(test_info.g2d_fd);
        return -1;
    }

    printf("ready to open file %s \n", test_info.filename[0]);
    if((test_info.fp[0] = fopen(test_info.filename[0], "rt")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[0]);
        ret = -1;
        goto out1;
    } else {
        printf("open file %s ok. \n", test_info.filename[0]);
    }

    ret = fread(src_addr, in_size, 1, test_info.fp[0]);
    printf("fread src file finish, ret = %d\n", ret);
    ion_flush_cache(src_addr, in_size);
    fclose(test_info.fp[0]);

    printf("ready to open file2 %s \n", test_info.filename[1]);
    src_fd2 = ion_memory_request(&src_addr2, in_size2);
    if(src_fd2 < 0) {
        printf("request src_mem2 failed! \n");
        ret = -1;
        goto out1;
    }

    printf("ready to open file2 %s \n", test_info.filename[1]);
    if((test_info.fp[1] = fopen(test_info.filename[1], "rt")) == NULL) {
        printf("open file2 %s fail. \n", test_info.filename[1]);
        ret = -1;
        goto out2;
    } else {
        printf("open file2 %s ok. \n", test_info.filename[1]);
    }

    ret = fread(src_addr2, in_size2, 1, test_info.fp[1]);
    printf("fread src file2 finish, ret = %d\n", ret);

	/* test image byte order in mem */
	/*
    unsigned int img_data;
	printf("+++src_addr data= %x+++\n", *((unsigned int *)src_addr2));
	memcpy((void *)&img_data, src_addr2, 4);

	printf("===src_img_data = %x=====\n", img_data);
	*/

    ion_flush_cache(src_addr2, in_size2);
    fclose(test_info.fp[1]);

    dst_fd = ion_memory_request(&dst_addr, out_size);
    if (dst_fd < 0) {
        printf("request dst_mem failed! \n");
        ret = -1;
        goto out2;
    }

    test_info.info.src_image[0].fd = src_fd;
    test_info.info.src_image[1].fd = src_fd2;
    test_info.info.dst_image.fd = dst_fd;

    test_info.info.src_image[0].bbuff = 1;
    test_info.info.src_image[1].bbuff = 1;
    test_info.info.dst_image.bbuff = 1;
    test_info.info.src_image[0].align[0] = 0;
    test_info.info.src_image[0].align[1] = test_info.info.src_image[0].align[0];
    test_info.info.src_image[0].align[2] = test_info.info.src_image[0].align[0];
    test_info.info.src_image[1].align[0] = 0;
    test_info.info.src_image[1].align[1] = test_info.info.src_image[1].align[0];
    test_info.info.src_image[1].align[2] = test_info.info.src_image[1].align[0];
    test_info.info.dst_image.align[0] = test_info.info.src_image[0].align[0];
    test_info.info.dst_image.align[1] = test_info.info.src_image[0].align[0];
    test_info.info.dst_image.align[2] = test_info.info.src_image[0].align[0];

    printf("src:alpha mode= %d, val= %d\n\n", test_info.info.src_image[0].mode, test_info.info.src_image[0].alpha);

    printf("src:format=0x%x,\n w=%d, h=%d, x=%d, y=%d, \n image_w=%d, image_h=%d, align=%d\n\n",
        test_info.info.src_image[0].format,
        test_info.info.src_image[0].clip_rect.w,
        test_info.info.src_image[0].clip_rect.h,
        test_info.info.src_image[0].clip_rect.x,
        test_info.info.src_image[0].clip_rect.y,
        test_info.info.src_image[0].width,
        test_info.info.src_image[0].height,
        test_info.info.src_image[0].align[0]);
    printf("src2:format=0x%x,\n w=%d, h=%d, x=%d, y=%d, \n image_w=%d, image_h=%d, align=%d\n\n",
        test_info.info.src_image[1].format, test_info.info.src_image[1].clip_rect.w,
        test_info.info.src_image[1].clip_rect.h,
        test_info.info.src_image[1].clip_rect.x,
        test_info.info.src_image[1].clip_rect.y,
        test_info.info.src_image[1].width,
        test_info.info.src_image[1].height,
        test_info.info.src_image[1].align[0]);

    printf("dst:format=0x%x, \n img w=%d, h=%d, \n rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
        test_info.info.dst_image.format,
        test_info.info.dst_image.width,
        test_info.info.dst_image.height,
        test_info.info.dst_image.clip_rect.x,
        test_info.info.dst_image.clip_rect.y,
        test_info.info.dst_image.clip_rect.w,
        test_info.info.dst_image.clip_rect.h,
        test_info.info.dst_image.align[0]);

    sleep(1);
    /* rotation */
    if(ioctl(test_info.g2d_fd, G2D_CMD_BLD_H, (unsigned long)(&test_info.info)) < 0)
    {
        printf("[%d][%s][%s]G2D_CMD_BLD_H failure!\n",__LINE__, __FILE__,__FUNCTION__);
        ret = -1;
        goto out3;
    }
    printf("[%d][%s][%s]G2D_CMD_BLD_H Successful!\n",__LINE__, __FILE__,__FUNCTION__);

    printf("ready to open dst file %s \n", test_info.filename[2]);
    if((test_info.fp[2] = fopen(test_info.filename[2], "wb+")) == NULL) {
        printf("open dst file %s fail. \n", test_info.filename[2]);
        ret = -1;
        goto out3;
    } else {
        printf("open dst file %s ok. \n", test_info.filename[2]);
    }
    /* save result data to file */
    printf("save result data to file %s \n", test_info.filename[2]);
    ion_flush_cache(dst_addr, out_size);
    ret = fwrite(dst_addr, out_size, 1, test_info.fp[2]);
    printf("fwrite,ret=%d\n", ret);
    fclose(test_info.fp[2]);

out3:
    ion_memory_release(dst_addr);
out2:
    ion_memory_release(src_addr2);
out1:
    ion_memory_release(src_addr);
    close(test_info.g2d_fd);
    return ret;
}

