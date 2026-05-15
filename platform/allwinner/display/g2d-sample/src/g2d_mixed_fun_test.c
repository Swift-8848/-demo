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
    g2d_lbc_rot rotate_info;
	struct mixer_para mixer_info;
	g2d_bld blend_info;
    char filename[4][64];
    FILE *fp[4];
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
        if ( ! strcmp(argv[i], "-in_fb")) {
            if (argc > i+4) {
                i++;
                p->rotate_info.blt.src_image_h.format = atoi(argv[i]);
                i++;
                p->rotate_info.blt.src_image_h.width = atoi(argv[i]);
                i++;
                p->rotate_info.blt.src_image_h.height = atoi(argv[i]);
            }    else {
                printf("-in_fb para err!\n\n");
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

        i++;
    }

    if(err > 0) {
        printf("example : ./g2d_mixer_rotate_test -in_fb 3 800 480  -src_file /tmp/bird_800x480_150.rgb \n");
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

/*
*	This test case is for the rotate + mixer(bld) G2D error problem that occurs in MR153.
*	The driver has fundamentally solved this problem.
*	First, rotate the image 90 degrees. For example, the width and height of
		an 800*480 image will become 480*800 after rotation.
*	Then scale the rotated image and stretch it back to 800*480.
*	Finally, blend the original image and the scaled image.
*/
int main(int argc, char **argv)
{
    unsigned long arg[6];
    int rv;
    int ret = -1;
    int fd0 = 0, fd1 = 0, fd2 = 0, fd3 = 0;
    int size;
    void *addr0 = NULL, *addr1 = NULL, *addr2 = NULL, *addr3 = NULL;

    install_sig_handler();
    memset(&test_info, 0, sizeof(struct test_info_t));

    rv = parse_cmdline(argc, argv, &test_info);
    if(rv < 0) {
        printf("parse_command fail");
        return -1;
    }

	sprintf(test_info.filename[1], "%s", "rotate_output.bin");
	sprintf(test_info.filename[2], "%s", "mixer_output.bin");
	sprintf(test_info.filename[3], "%s", "blender_out.bin");

    if((test_info.g2d_fd = open("/dev/g2d",O_RDWR)) == -1) {
        printf("open g2d device fail!\n");
        return -1;
    }

    size = test_info.rotate_info.blt.src_image_h.width * test_info.rotate_info.blt.src_image_h.height * 4;
    printf("mem size:%d\n", size);

	/* STEP1 : ROTATE */
    /* alloc mem */
    fd0 = ion_memory_request(&addr0, size);
    printf("+++fd0 = %d\n", fd0);
    if (fd0 < 0) {
         printf("ion_memory_request fd0 failed!\n");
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

    fread(addr0, size, 1, test_info.fp[0]);
    fclose(test_info.fp[0]);
    ion_flush_cache(addr0, size);

    fd1 = ion_memory_request(&addr1, size);
    printf("+++fd1 = %d\n", fd1);
    if (fd1 < 0) {
        printf("ion_memory_request fd1 failed!\n");
        goto out1;
    }

	test_info.rotate_info.blt.flag_h = G2D_ROT_90;
	test_info.rotate_info.blt.src_image_h.fd = fd0;
	test_info.rotate_info.blt.src_image_h.bbuff = 1;
	test_info.rotate_info.blt.src_image_h.align[0] = 0;
    test_info.rotate_info.blt.src_image_h.align[1] = 0;
    test_info.rotate_info.blt.src_image_h.align[2] = 0;
	test_info.rotate_info.blt.src_image_h.clip_rect.x = 0;
    test_info.rotate_info.blt.src_image_h.clip_rect.y = 0;
    test_info.rotate_info.blt.src_image_h.clip_rect.w = test_info.rotate_info.blt.src_image_h.width;
    test_info.rotate_info.blt.src_image_h.clip_rect.h = test_info.rotate_info.blt.src_image_h.height;

	test_info.rotate_info.blt.dst_image_h.fd = fd1;
    test_info.rotate_info.blt.dst_image_h.bbuff = 1;
    test_info.rotate_info.blt.dst_image_h.align[0] = 0;
    test_info.rotate_info.blt.dst_image_h.align[1] = 0;
    test_info.rotate_info.blt.dst_image_h.align[2] = 0;
	test_info.rotate_info.blt.dst_image_h.clip_rect.x = 0;
    test_info.rotate_info.blt.dst_image_h.clip_rect.y = 0;
	test_info.rotate_info.blt.dst_image_h.clip_rect.w = test_info.rotate_info.blt.src_image_h.height;
    test_info.rotate_info.blt.dst_image_h.clip_rect.h = test_info.rotate_info.blt.src_image_h.width;
	test_info.rotate_info.blt.dst_image_h.format = test_info.rotate_info.blt.src_image_h.format;
    test_info.rotate_info.blt.dst_image_h.width = test_info.rotate_info.blt.src_image_h.height;
    test_info.rotate_info.blt.dst_image_h.height = test_info.rotate_info.blt.src_image_h.width;

	if(ioctl(test_info.g2d_fd, G2D_CMD_BITBLT_H, (unsigned long)(&test_info.rotate_info.blt)) < 0)
    {
        printf("[%d][%s][%s]G2D_CMD_BITBLT_H failure!\n",__LINE__, __FILE__,__FUNCTION__);
        ret = -1;
        goto out2;
    }
    printf("[%d][%s][%s]G2D_CMD_BITBLT_H Successful!\n",__LINE__, __FILE__,__FUNCTION__);

	printf("ready to open dst file %s \n", test_info.filename[1]);
    if((test_info.fp[1] = fopen(test_info.filename[1], "wb+")) == NULL) {
        printf("open file %s fail. \n", test_info.filename[1]);
        ret = -1;
        goto out2;
    } else {
        /* save rotate result data to file */
    	ion_flush_cache(addr1, size);
    	ret = fwrite(addr1, size, 1, test_info.fp[1]);
		fclose(test_info.fp[1]);
	}
    printf("fwrite,ret=%d\n", ret);


	/* STEP2 : MIXER scaler*/
	fd2 = ion_memory_request(&addr2, size);
    printf("+++fd2 = %d\n", fd2);
    if (fd2 < 0) {
        printf("ion_memory_request fd2 failed!\n");
        goto out1;
    }

	test_info.mixer_info.flag_h = G2D_BLT_NONE_H;
    test_info.mixer_info.op_flag = OP_BITBLT;

	test_info.mixer_info.src_image_h.fd = fd1;
    test_info.mixer_info.src_image_h.bbuff = 1;
    test_info.mixer_info.src_image_h.align[0] = 0;
    test_info.mixer_info.src_image_h.align[1] = 0;
    test_info.mixer_info.src_image_h.align[2] = 0;
	test_info.mixer_info.src_image_h.format = test_info.rotate_info.blt.dst_image_h.format;
    test_info.mixer_info.src_image_h.width = test_info.rotate_info.blt.dst_image_h.width;
    test_info.mixer_info.src_image_h.height = test_info.rotate_info.blt.dst_image_h.height;
	test_info.mixer_info.src_image_h.clip_rect.x = 0;
    test_info.mixer_info.src_image_h.clip_rect.y = 0;
    test_info.mixer_info.src_image_h.clip_rect.w = test_info.rotate_info.blt.dst_image_h.width;
    test_info.mixer_info.src_image_h.clip_rect.h = test_info.rotate_info.blt.dst_image_h.height;

	test_info.mixer_info.dst_image_h.fd = fd2;
    test_info.mixer_info.dst_image_h.bbuff = 1;
    test_info.mixer_info.dst_image_h.align[0] = 0;
    test_info.mixer_info.dst_image_h.align[1] = 0;
    test_info.mixer_info.dst_image_h.align[2] = 0;
	test_info.mixer_info.dst_image_h.format = test_info.rotate_info.blt.src_image_h.format;
    test_info.mixer_info.dst_image_h.width = test_info.rotate_info.blt.src_image_h.width;
    test_info.mixer_info.dst_image_h.height = test_info.rotate_info.blt.src_image_h.height;
	test_info.mixer_info.dst_image_h.clip_rect.x = 0;
    test_info.mixer_info.dst_image_h.clip_rect.y = 0;
    test_info.mixer_info.dst_image_h.clip_rect.w = test_info.mixer_info.dst_image_h.width;
	test_info.mixer_info.dst_image_h.clip_rect.h = test_info.mixer_info.dst_image_h.height;

    arg[0] = (unsigned long)&test_info.mixer_info;
    arg[1] = 1;
    if (ioctl(test_info.g2d_fd, G2D_CMD_MIXER_TASK, arg) < 0) {
        printf("[%d][%s][%s]G2D_CMD_MIXER_TASK failure!\n", __LINE__,
               __FILE__, __FUNCTION__);
        goto out3;
    }
    printf("[%d][%s][%s]G2D_CMD_MIXER_TASK Successful!\n", __LINE__,
           __FILE__, __FUNCTION__);

    printf("save result data to file\n");


    if((test_info.fp[2] = fopen(test_info.filename[2], "wb+")) == NULL) {
        printf("open file %s fail.\n",  test_info.filename[2]);
        ret = -1;
        goto out3;
    } else {
        ion_flush_cache(addr2, size);
        ret = fwrite(addr2, size, 1, test_info.fp[2]);
        printf("Frame2 saved\n");
        fclose(test_info.fp[2]);
    }


	/* STEP3 : blend*/
	test_info.blend_info.bld_cmd = G2D_BLD_SRCOVER;

	fd3 = ion_memory_request(&addr3, size);
    printf("+++fd3 = %d\n", fd3);
    if (fd3 < 0) {
        printf("ion_memory_request fd3 failed!\n");
        goto out1;
    }

	test_info.blend_info.src_image[0].fd = fd0;
    test_info.blend_info.src_image[0].bbuff = 1;
    test_info.blend_info.src_image[0].align[0] = 0;
    test_info.blend_info.src_image[0].align[1] = 0;
    test_info.blend_info.src_image[0].align[2] = 0;
	test_info.blend_info.src_image[0].format = test_info.rotate_info.blt.src_image_h.format;
    test_info.blend_info.src_image[0].width = test_info.rotate_info.blt.src_image_h.width;
    test_info.blend_info.src_image[0].height = test_info.rotate_info.blt.src_image_h.height;
	test_info.blend_info.src_image[0].clip_rect.x = 0;
    test_info.blend_info.src_image[0].clip_rect.y = 0;
    test_info.blend_info.src_image[0].clip_rect.w = test_info.rotate_info.blt.src_image_h.width;
    test_info.blend_info.src_image[0].clip_rect.h = test_info.rotate_info.blt.src_image_h.height;
	test_info.blend_info.src_image[0].mode = G2D_GLOBAL_ALPHA;
	test_info.blend_info.src_image[0].alpha = 0x50;

	test_info.blend_info.src_image[1].fd = fd2;
    test_info.blend_info.src_image[1].bbuff = 1;
    test_info.blend_info.src_image[1].align[0] = 0;
    test_info.blend_info.src_image[1].align[1] = 0;
    test_info.blend_info.src_image[1].align[2] = 0;
	test_info.blend_info.src_image[1].format = test_info.rotate_info.blt.src_image_h.format;
    test_info.blend_info.src_image[1].width = test_info.rotate_info.blt.src_image_h.width;
    test_info.blend_info.src_image[1].height = test_info.rotate_info.blt.src_image_h.height;
	test_info.blend_info.src_image[1].clip_rect.x = 0;
    test_info.blend_info.src_image[1].clip_rect.y = 0;
    test_info.blend_info.src_image[1].clip_rect.w = test_info.rotate_info.blt.src_image_h.width;
    test_info.blend_info.src_image[1].clip_rect.h = test_info.rotate_info.blt.src_image_h.height;
	test_info.blend_info.src_image[1].mode = G2D_GLOBAL_ALPHA;
	test_info.blend_info.src_image[1].alpha = 0x60;

	test_info.blend_info.dst_image.fd = fd3;
    test_info.blend_info.dst_image.bbuff = 1;
    test_info.blend_info.dst_image.align[0] = 0;
    test_info.blend_info.dst_image.align[1] = 0;
    test_info.blend_info.dst_image.align[2] = 0;
	test_info.blend_info.dst_image.format = test_info.rotate_info.blt.src_image_h.format;
    test_info.blend_info.dst_image.width = test_info.rotate_info.blt.src_image_h.width;
    test_info.blend_info.dst_image.height = test_info.rotate_info.blt.src_image_h.height;
	test_info.blend_info.dst_image.clip_rect.x = 0;
    test_info.blend_info.dst_image.clip_rect.y = 0;
    test_info.blend_info.dst_image.clip_rect.w = test_info.rotate_info.blt.src_image_h.width;
	test_info.blend_info.dst_image.clip_rect.h = test_info.rotate_info.blt.src_image_h.height;
	test_info.blend_info.src_image[0].mode = G2D_GLOBAL_ALPHA;
	test_info.blend_info.src_image[0].alpha = 0xff;

    if(ioctl(test_info.g2d_fd, G2D_CMD_BLD_H, (unsigned long)(&test_info.blend_info)) < 0)
    {
        printf("[%d][%s][%s]G2D_CMD_BLD_H failure!\n",__LINE__, __FILE__,__FUNCTION__);
        ret = -1;
        goto out4;
    }
    printf("[%d][%s][%s]G2D_CMD_BLD_H Successful!\n",__LINE__, __FILE__,__FUNCTION__);

    printf("save result data to file\n");

    if((test_info.fp[3] = fopen(test_info.filename[3], "wb+")) == NULL) {
        printf("open file %s fail.\n",  test_info.filename[3]);
        ret = -1;
        goto out4;
    } else {
        ion_flush_cache(addr3, size);
        ret = fwrite(addr3, size, 1, test_info.fp[3]);
        printf("Frame3 saved\n");
        fclose(test_info.fp[3]);
    }

out4:
    ion_memory_release(addr3);
out3:
    ion_memory_release(addr2);
out2:
    ion_memory_release(addr1);
out1:
    ion_memory_release(addr0);
    close(test_info.g2d_fd);
    return ret;
}
