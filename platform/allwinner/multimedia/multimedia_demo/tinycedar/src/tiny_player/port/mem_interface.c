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
/*
 * =====================================================================================
 *
 *       Filename:  misc.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  2022年03月31日 16时23分04秒
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#include <stdlib.h>
#include <stdio.h>
#include "ion_mem_alloc.h"

static struct SunxiMemOpsS *ionHdle = NULL;

/*
*初始化操作
*根据实际情况，可以不实现
*/
int mem_init(void)
{
    int ret;
    ionHdle = GetMemAdapterOpsS();
	ret = ionHdle->open();
	if (ret != 0)
    {
		printf("pico open ION error: %d\n", ret);
        return -1;
	}

    return 0;
}

//退出操作
//根据实际情况，可以不实现
int mem_exit(void)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return -1;
    }
    ionHdle->close();
    ionHdle = NULL;
    return 0;
}

//申请物理连续内存
void* mem_palloc(int size)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return NULL;
    }
    printf("ionHdle->palloc = %p\n",ionHdle->palloc);
    return ionHdle->palloc(size);
}

//释放由palloc申请的内存
void mem_pfree(void* viraddr,int size)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return;
    }
    ionHdle->pfree(viraddr);
}

//虚拟转物理地址
void* mem_va2pa(void *viraddr)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return NULL;
    }

    return ionHdle->cpu_get_phyaddr(viraddr);
}

//物理转虚拟地址
void* mem_pa2va(void *phyaddr)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return NULL;
    }

    return ionHdle->cpu_get_viraddr(phyaddr);
}

//由fd获取虚拟地址
void* mem_fd2va(int fd)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return NULL;
    }

    return ionHdle->get_viraddr_byFd(fd);
}

//由虚拟地址获取fd
int mem_va2fd(void *viraddr)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return -1;
    }

    return ionHdle->get_bufferFd(viraddr);
}

//刷dcache，同步数据
void mem_flush_cache(void *viraddr, int size)
{
    if(!ionHdle)
    {
        printf("pico ION NULL!\n");
        return;
    }
    ionHdle->flush_cache(viraddr,size);
}
