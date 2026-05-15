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

static int src_width, src_height, dst_width, dst_height;
static int round = 0, end_flag = 0;
struct test_info_t
{
    int g2d_fd;
    struct SunxiMemOpsS *pMemops;
    int fps;
    struct mixer_para para;
    char filename[2][64];
    FILE *fp[2];
};

static struct test_info_t test_info;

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
        if ( ! strcmp(argv[i], "-out_fb")) {
            if (argc > i+4) {
                i++;
                p->para.dst_image_h.format = atoi(argv[i]);
                i++;
                dst_width = p->para.dst_image_h.width = atoi(argv[i]);
                i++;
                dst_height = p->para.dst_image_h.height = atoi(argv[i]);
            }    else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }


        if ( ! strcmp(argv[i], "-dst_rect")) {
            if (argc > i+4) {
                i++;
                p->para.dst_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->para.dst_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->para.dst_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->para.dst_image_h.clip_rect.h = atoi(argv[i]);
            }    else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-in_fb")) {
            if (argc > i+4) {
                i++;
                p->para.src_image_h.format = atoi(argv[i]);
                i++;
                src_width = p->para.src_image_h.width = atoi(argv[i]);
                i++;
                src_height = p->para.src_image_h.height = atoi(argv[i]);
            }    else {
                printf("-in_fb para err!\n\n");
                err ++;
            }
        }

        if (!strcmp(argv[i], "-src_rect")) {
            if (argc > i + 4) {
                i++;
                p->para.src_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->para.src_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->para.src_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->para.src_image_h.clip_rect.h = atoi(argv[i]);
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

		if ( ! strcmp(argv[i], "-round")) {
            if (argc > i+1) {
                i++;
                round = atoi(argv[i]);
                printf("round = %d\n", round);
            }    else {
                printf("no file described!!\n");
                err ++;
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
		printf("example : g2d_mixer_performance -in_fb 3 800 480  -src_rect 0 0 800 480  -src_file /tmp/bike_800x480_150.rgb \
							-out_fb 42 1920 1080 -dst_rect 0 0 1920 1080 -dst_file /tmp/bike_mixer_perf_test.rgb -round 20 \n");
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
            if (first > round + 4) {
                end_flag = 1;
				return;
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
    int src_fd = 0, dst_fd = 0;
    void *src_addr = NULL;
    void *dst_addr = NULL;
	int i = 0;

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

    in_size = test_info.para.src_image_h.width * test_info.para.src_image_h.height * 4;
    out_size = test_info.para.dst_image_h.width * test_info.para.dst_image_h.height * 4;
    printf("in_size:%d, out_size=%d\n", in_size, out_size);

    src_fd = ion_memory_request(&src_addr, in_size);
    printf("+++src_fd = %d\n", src_fd);
    if (src_fd < 0) {
        printf("ion_memory_request src fd failed!\n");
		ret = -1;
        goto out;
    }

    printf("ready to open src file %s \n", test_info.filename[0]);
    if((test_info.fp[0] = fopen(test_info.filename[0], "rt")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[0]);
        ret = -1;
        goto out1;
    } else
        printf("open file %s ok. \n", test_info.filename[0]);

    ret = fread(src_addr, in_size, 1, test_info.fp[0]);
	if (ret != 1) {
		printf("fread %d Byte from %s fail!\n", in_size, test_info.filename[0]);
		goto out2;
	}

    printf("read file %s ,ret = %d \n", test_info.filename[0], ret);
    ion_flush_cache(src_addr, in_size);


	dst_fd = ion_memory_request(&dst_addr, out_size);
    printf("+++dst_fd = %d\n", dst_fd);
    if (dst_fd < 0) {
        printf("ion_memory_request dst fd failed!\n");
        fclose(test_info.fp[1]);
        ret = -1;
        goto out2;
    }

    printf("ready to open dst file %s \n", test_info.filename[1]);
    if((test_info.fp[1] = fopen(test_info.filename[1], "wb+")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[1]);
        ret = -1;
        goto out2;
    } else
        printf("open file %s ok. \n", test_info.filename[1]);

    test_info.para.src_image_h.fd = src_fd;
    test_info.para.dst_image_h.fd = dst_fd;

	test_info.para.op_flag = OP_BITBLT;
	test_info.para.flag_h = G2D_BLT_NONE_H;

    test_info.para.src_image_h.bbuff = 1;
    test_info.para.dst_image_h.bbuff = 1;
    test_info.para.src_image_h.align[0] = 0;
    test_info.para.src_image_h.align[1] = test_info.para.src_image_h.align[0];
    test_info.para.src_image_h.align[2] = test_info.para.src_image_h.align[0];
    test_info.para.dst_image_h.align[0] = test_info.para.src_image_h.align[0];
    test_info.para.dst_image_h.align[1] = test_info.para.src_image_h.align[0];
    test_info.para.dst_image_h.align[2] = test_info.para.src_image_h.align[0];

    printf("src:format=0x%x, image_w=%d, image_h=%d, rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
            test_info.para.src_image_h.format,
			test_info.para.src_image_h.width,
            test_info.para.src_image_h.height,
			test_info.para.src_image_h.clip_rect.x,
            test_info.para.src_image_h.clip_rect.y,
            test_info.para.src_image_h.clip_rect.w,
            test_info.para.src_image_h.clip_rect.h,
            test_info.para.src_image_h.align[0]);

    printf("dst:format=0x%x, image_w=%d, image_h=%d, rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
            test_info.para.dst_image_h.format,
            test_info.para.dst_image_h.width,
            test_info.para.dst_image_h.height,
            test_info.para.dst_image_h.clip_rect.x,
            test_info.para.dst_image_h.clip_rect.y,
            test_info.para.dst_image_h.clip_rect.w,
            test_info.para.dst_image_h.clip_rect.h,
            test_info.para.dst_image_h.align[0]);
    printf("fsp set %d\n", test_info.fps);

	unsigned long arg[2];
    arg[0] = (unsigned long)&test_info.para;
    arg[1] = 1;
    /* mixer */
    while(1)
	{
		if (ioctl(test_info.g2d_fd, G2D_CMD_MIXER_TASK, (void *)(arg)) < 0) {
            printf("[%d][%s][%s]G2D_CMD_MIXER_TASK failure!\n", __LINE__,
                    __FILE__, __FUNCTION__);
            ret = -1;
            goto out2;
        }

        show_fps();
		if (end_flag)
			break;
	}

	ion_flush_cache(dst_addr, out_size);
	printf("writing file...\n");
	ret = fwrite((void*)dst_addr, out_size, 1, test_info.fp[1]);
    printf("ret = %d\n", ret);
	if (ret != 1) {
		printf("Error: Failed to write data to file");
		ret = -1;
		goto out2;
	}

out2:
	if (test_info.fp[0]) {
		fclose(test_info.fp[0]);
	}

	if (test_info.fp[1]) {
		fclose(test_info.fp[1]);
	}

out1:
	if(src_addr){
		ion_memory_release(src_addr);
	}

	if(dst_addr){
		ion_memory_release(dst_addr);
	}
out:
	close(test_info.g2d_fd);

    return ret;
}

