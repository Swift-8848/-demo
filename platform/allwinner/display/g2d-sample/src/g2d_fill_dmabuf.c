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
    g2d_fillrect_h info;
    char filename[64];
    char out_filename[64];
    FILE *fp;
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

    while(i<argc) {
        printf("%s ",argv[i]);
        i++;
    }
    printf("\n");

    i = 0;
    while(i < argc) {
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

        if ( ! strcmp(argv[i], "-dst_rect")) {
            if (argc > i+4) {
                i++;
                p->info.dst_image_h.clip_rect.x = atoi(argv[i]);
                i++;
                p->info.dst_image_h.clip_rect.y = atoi(argv[i]);
                i++;
                p->info.dst_image_h.clip_rect.w = atoi(argv[i]);
                i++;
                p->info.dst_image_h.clip_rect.h = atoi(argv[i]);
            }    else {
                printf("-out_fb para err!\n\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-out_file")) {
            if (argc > i+1) {
                i++;
                p->out_filename[0] = '\0';
                sprintf(p->out_filename,"%s",argv[i]);
                printf("out_file=%s\n", argv[i]);
            }    else {
                printf("no file described!!\n");
                err ++;
            }
        }

        if ( ! strcmp(argv[i], "-color")) {
            if (argc > i+1) {
                i+=1;
                p->info.dst_image_h.color = atoll(argv[i]);
            }
        }

#if G2D_GRADIENT_FC_TEST
		if (!strcmp(argv[i], "-fc_mode")) {
			if (argc > i + 1) {
			    i++;
			    p->info.dst_image_h.fc_cfg.mode = atoi(argv[i]);
			} else {
			    printf("-fc_mode para err!\n\n");
			    err ++;
			}
		}

		if (!strcmp(argv[i], "-clap")) {
			if (argc > i + 1) {
			    i++;
			    p->info.dst_image_h.fc_cfg.clap = atoi(argv[i]);
			} else {
			    printf("-clap para err!\n\n");
			    err ++;
			}
		}

		if (!strcmp(argv[i], "-alpha_step")) {
			if (argc > i + 1) {
			    i++;
			    p->info.dst_image_h.fc_cfg.alpha_step = atoi(argv[i]);
			} else {
			    printf("-alpha_step para err!\n\n");
			    err ++;
			}
		}

		if (!strcmp(argv[i], "-red_step")) {
			if (argc > i + 1) {
			    i++;
			    p->info.dst_image_h.fc_cfg.red_step = atoi(argv[i]);
			} else {
			    printf("-red_step para err!\n\n");
			    err ++;
			}
		}

		if (!strcmp(argv[i], "-green_step")) {
			if (argc > i + 1) {
			    i++;
			    p->info.dst_image_h.fc_cfg.green_step = atoi(argv[i]);
			} else {
			    printf("-green_step para err!\n\n");
			    err ++;
			}
        }

		if (!strcmp(argv[i], "-blue_step")) {
			if (argc > i + 1) {
				i++;
				p->info.dst_image_h.fc_cfg.blue_step = atoi(argv[i]);
			} else {
			    printf("-blue_step para err!\n\n");
			    err ++;
			}
		}
#endif
		if ( ! strcmp(argv[i], "-alpha_mode")) {
			if (argc > i+1) {
			    i+=1;
			    p->info.dst_image_h.mode = atoi(argv[i]);
			}
		}

		if ( ! strcmp(argv[i], "-alpha")) {
			if (argc > i+1) {
			    i+=1;
			    p->info.dst_image_h.alpha = atoi(argv[i]);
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
    int out_size;
    int dst_fd = 0;
    void *virt_addr = NULL;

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

    out_size = test_info.info.dst_image_h.width * test_info.info.dst_image_h.height * 4;
    printf("out_size=%d\n", out_size);

    dst_fd = ion_memory_request(&virt_addr, out_size);
    if(dst_fd < 0) {
        printf("request dst_mem failed! \n");
        close(test_info.g2d_fd);
        return -1;
    }

    test_info.info.dst_image_h.fd = dst_fd;

    printf("dst:format=0x%x,color=0x%x \n w=%d, h=%d, \n rect x=%d, y=%d, w=%d, h=%d, align=%d\n\n",
        test_info.info.dst_image_h.format, test_info.info.dst_image_h.color,
        test_info.info.dst_image_h.width, test_info.info.dst_image_h.height,
        test_info.info.dst_image_h.clip_rect.x, test_info.info.dst_image_h.clip_rect.y,
        test_info.info.dst_image_h.clip_rect.w, test_info.info.dst_image_h.clip_rect.h,
        test_info.info.dst_image_h.align[0]);

    sleep(1);
    /* fill color */
    if(ioctl(test_info.g2d_fd, G2D_CMD_FILLRECT_H, (unsigned long)(&test_info.info)) < 0)
    {
        printf("[%d][%s][%s]G2D_CMD_FILLRECT_H failure!\n",__LINE__, __FILE__, __FUNCTION__);
        ret = -1;
        goto out;
    }
    printf("[%d][%s][%s]G2D_CMD_FILLRECT_H Successful!\n",__LINE__, __FILE__, __FUNCTION__);

    /* save result data to file */
    printf("ready to open dst file %s \n", test_info.filename);
    if((test_info.fp = fopen(test_info.out_filename, "wb+")) == NULL) {
        printf("open file %s fail. \n", test_info.out_filename);
        ret = -1;
        goto out;
    } else {
        printf("open file %s ok. \n", test_info.out_filename);
    }
    printf("save result data to file %s \n", test_info.out_filename);
    /* save result data to file */
    printf("==out_size=%d, addr=%p==\n", out_size, virt_addr);
    ion_flush_cache(virt_addr, out_size);
    ret = fwrite(virt_addr, out_size, 1, test_info.fp);
    printf("fwrite,ret=%d\n", ret);
    fclose(test_info.fp);

out:
    ion_memory_release(virt_addr);
    close(test_info.g2d_fd);
    return ret;
}

