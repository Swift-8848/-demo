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
#include <sys/time.h>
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
    int is_lbc;
    int is_compare;
    int fps;
    g2d_lbc_rot info;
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

    /* default does not control fps */
    p->fps = -1;

    while (i < argc) {
        printf("%s ", argv[i]);
        i++;
    }
    printf("\n");

    i = 0;
    while(i < argc) {
        //rotation mode
        if ( ! strcmp(argv[i], "-flag")) {
            if (argc > i+1) {
                i+=1;
                p->info.blt.flag_h = atoi(argv[i]);
            }
        }

        if ( ! strcmp(argv[i], "-out_fb")) {
            if (argc > i+4) {
                i++;
                p->info.blt.dst_image_h.format = atoi(argv[i]);
                i++;
                p->info.blt.dst_image_h.width = atoi(argv[i]);
                i++;
                p->info.blt.dst_image_h.height = atoi(argv[i]);
            }    else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-dst_rect")) {
            if (argc > i+4) {
                i++;
                p->info.blt.dst_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->info.blt.dst_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->info.blt.dst_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->info.blt.dst_image_h.clip_rect.h = atoi(argv[i]);
            }    else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-in_fb")) {
            if (argc > i+4) {
                i++;
                p->info.blt.src_image_h.format = atoi(argv[i]);
                i++;
                p->info.blt.src_image_h.width = atoi(argv[i]);
                i++;
                p->info.blt.src_image_h.height = atoi(argv[i]);
            }    else {
                printf("-in_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_rect")) {
            if (argc > i + 4) {
                i++;
                p->info.blt.src_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->info.blt.src_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->info.blt.src_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->info.blt.src_image_h.clip_rect.h = atoi(argv[i]);
            }    else {
                printf("-src_rect para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-src_file")) {
            if (argc > i+1) {
                i++;
                p->filename[0][0] = '\0';
                sprintf(p->filename[0], "%s", argv[i]);
                printf("src_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-dst_file")) {
            if (argc > i+1) {
                i++;
                p->filename[1][0] = '\0';
                sprintf(p->filename[1], "%s", argv[i]);
                printf("dst_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-vs_file")) {
            if (argc > i+1) {
                i++;
                p->filename[2][0] = '\0';
                sprintf(p->filename[2], "%s", argv[i]);
                printf("vs_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-lbc")) {
            if (argc > i+1) {
                i+=1;
                p->is_lbc = atoi(argv[i]);
            }
        }

        if (!strcmp(argv[i], "-cmp_ratio")) {
            if (argc > i+1) {
                i+=1;
                p->info.lbc_cmp_ratio = atoi(argv[i]);
            }
        }

        if (!strcmp(argv[i], "-enc_lossy")) {
            if (argc > i+1) {
                i+=1;
                p->info.enc_is_lossy = atoi(argv[i]);
            }
        }

        if (!strcmp(argv[i], "-dec_lossy")) {
            if (argc > i+1) {
                i+=1;
                p->info.dec_is_lossy = atoi(argv[i]);
            }
        }

        if (!strcmp(argv[i], "-compare")) {
            if (argc > i+1) {
                i+=1;
                p->is_compare = atoi(argv[i]);
            }
        }

	if ( ! strcmp(argv[i], "-fps")) {
            if (argc > i+1) {
                i+=1;
		p->fps = atoi(argv[i]);

		if (p->fps <= 0)
			printf("fps value err \n");
            }
        }
        i++;
    }

    if(err > 0) {
        printf("example : ./test -flag 1024 -lbc 1 -cmp_ratio 400 -enc_lossy 1 -dec_lossy 1 -in_fb 42 1920 1088 -src_rect 0 0 1920 1088 -out_fb 42 1920 1088 -dst_rect 0 0 1920 1088 -src_file XX -dst_file XX \n");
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
    SunxiMemFlushCache(test_info.pMemops, virt_addr, mem_size);
}

static void show_fps(void) {
    static struct timeval new, old;
    static uint32_t cur_fps, avg_fps, max_fps, min_fps = 60, fps_cnt, first;
    gettimeofday(&new, NULL);
    if (new.tv_sec * 1000 - old.tv_sec * 1000 >= 1000) {
        if (first > 4) {
            if (first > 64) {
                fps_cnt = 0;
                avg_fps = 0;
                max_fps = 0;
                min_fps = 60;
                first = 4;
            }
            fps_cnt++;
            avg_fps += cur_fps;
            if (max_fps < cur_fps)
                max_fps = cur_fps;
            if (min_fps > cur_fps)
                min_fps = cur_fps;
        }
        if (fps_cnt > 0)
            printf("g2d_performance fps_cnt=%u cur_fps=%u, max_fps=%u, "
                    "min_fps=%u, avg_fps=%.2f\n", fps_cnt, cur_fps, max_fps,
                    min_fps, (float) avg_fps / (float) fps_cnt);
        first++;
        old = new;
        cur_fps = 0;
    } else {
        cur_fps++;
    }
}

int main(int argc, char **argv)
{
    int rv;
    int ret;
    int in_size, out_size;
    int src_fd = 0, dst_fd = 0, vs_fd = 0;
    void *src_addr = NULL;
    void *dst_addr = NULL;
    void *vs_addr = NULL;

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

    in_size = test_info.info.blt.src_image_h.width * test_info.info.blt.src_image_h.height * 3 / 2;
    out_size = test_info.info.blt.dst_image_h.width * test_info.info.blt.dst_image_h.height * 3 / 2;
    printf("in_size:%d, out_size=%d\n", in_size, out_size);

    src_fd = ion_memory_request(&src_addr, in_size);
    printf("+++src_fd = %d\n", src_fd);
    if (src_fd < 0) {
        printf("ion_memory_request src fd failed!\n");
        close(test_info.g2d_fd);
        return -1;
    }

    printf("ready to open src file %s \n", test_info.filename[0]);
    if((test_info.fp[0] = fopen(test_info.filename[0], "rt")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[0]);
        ret = -1;
        goto out1;
    } else
        printf("open file %s ok. \n", test_info.filename[0]);
    ret = fread(src_addr, in_size, 1, test_info.fp[0]);
    printf("read file %s ,ret = %d \n", test_info.filename[0], ret);
    ion_flush_cache(src_addr, in_size);
    fclose(test_info.fp[0]);

    printf("ready to open dst file %s \n", test_info.filename[1]);
    if((test_info.fp[1] = fopen(test_info.filename[1], "wb+")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[1]);
        ret = -1;
        goto out1;
    } else
        printf("open file %s ok. \n", test_info.filename[1]);

    dst_fd = ion_memory_request(&dst_addr, out_size);
    printf("+++dst_fd = %d\n", dst_fd);
    if (dst_fd < 0) {
        printf("ion_memory_request dst fd failed!\n");
        fclose(test_info.fp[1]);
        ret = -1;
        goto out1;
    }

    vs_fd = ion_memory_request(&vs_addr, out_size);
    printf("+++vs_fd = %d\n", vs_fd);
    if (vs_fd < 0) {
        printf("ion_memory_request vs fd failed!\n");
        ret = -1;
        goto out2;
    }

    printf("ready to open vs file %s \n", test_info.filename[2]);
    if((test_info.fp[2] = fopen(test_info.filename[2], "rt")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[2]);
        ret = -1;
        goto out3;
    } else
        printf("open file %s ok. \n", test_info.filename[2]);
    ret = fread(vs_addr, out_size, 1, test_info.fp[2]);
    printf("read file %s ,ret = %d \n", test_info.filename[2], ret);
    ion_flush_cache(vs_addr, out_size);
    fclose(test_info.fp[2]);

    test_info.info.blt.src_image_h.fd = src_fd;
    test_info.info.blt.dst_image_h.fd = dst_fd;

    test_info.info.blt.src_image_h.bbuff = 1;
    test_info.info.blt.dst_image_h.bbuff = 1;
    test_info.info.blt.src_image_h.align[0] = 0;
    test_info.info.blt.src_image_h.align[1] = test_info.info.blt.src_image_h.align[0];
    test_info.info.blt.src_image_h.align[2] = test_info.info.blt.src_image_h.align[0];
    test_info.info.blt.dst_image_h.align[0] = test_info.info.blt.src_image_h.align[0];
    test_info.info.blt.dst_image_h.align[1] = test_info.info.blt.src_image_h.align[0];
    test_info.info.blt.dst_image_h.align[2] = test_info.info.blt.src_image_h.align[0];

    printf("src:format=0x%x, w=%d, h=%d, x=%d, y=%d, image_w=%d, image_h=%d, align=%d\n\n",
            test_info.info.blt.src_image_h.format,
            test_info.info.blt.src_image_h.clip_rect.w,
            test_info.info.blt.src_image_h.clip_rect.h,
            test_info.info.blt.src_image_h.clip_rect.x,
            test_info.info.blt.src_image_h.clip_rect.y,
            test_info.info.blt.src_image_h.width,
            test_info.info.blt.src_image_h.height,
            test_info.info.blt.src_image_h.align[0]);

    printf("dst:format=0x%x, img w=%d, h=%d, rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
            test_info.info.blt.dst_image_h.format,
            test_info.info.blt.dst_image_h.width,
            test_info.info.blt.dst_image_h.height,
            test_info.info.blt.dst_image_h.clip_rect.x,
            test_info.info.blt.dst_image_h.clip_rect.y,
            test_info.info.blt.dst_image_h.clip_rect.w,
            test_info.info.blt.dst_image_h.clip_rect.h,
            test_info.info.blt.dst_image_h.align[0]);
    printf("fsp set %d\n", test_info.fps);
    printf("[G2D] LBC=%d\n", test_info.is_lbc);

    /* rotation */
    while (1) {
        if (test_info.is_lbc) {
            if (ioctl(test_info.g2d_fd, G2D_CMD_LBC_ROT,
                    (unsigned long) (&test_info.info)) < 0) {
                printf("[%d][%s][%s]G2D_CMD_LBC_ROT failure!\n", __LINE__,
                        __FILE__, __FUNCTION__);
                ret = -1;
                goto out3;
            }
        } else {
            if (ioctl(test_info.g2d_fd, G2D_CMD_BITBLT_H,
                    (unsigned long) (&test_info.info.blt)) < 0) {
                printf("[%d][%s][%s]G2D_CMD_BITBLT_H failure!\n", __LINE__,
                        __FILE__, __FUNCTION__);
                ret = -1;
                goto out3;
            }
        }

        if (test_info.is_compare) {
            ion_flush_cache(dst_addr, out_size);
            fwrite(dst_addr, out_size, 1, test_info.fp[1]);
            ret = memcmp(vs_addr, dst_addr, out_size);

            if (ret > 0) {
                printf("vs_ion is less than dst_ion\n");
                break;
            } else if (ret < 0) {
                printf("dst_ion is less than vs_ion\n");
                break;
            }
        }

        show_fps();

	if (test_info.fps > 0)
		usleep(((1000*1000)/test_info.fps));
    }

out3:
    ion_memory_release(vs_addr);
out2:
    ion_memory_release(dst_addr);
    fclose(test_info.fp[1]);
out1:
    ion_memory_release(src_addr);
    close(test_info.g2d_fd);
    return ret;
}

