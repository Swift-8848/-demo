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
#define LOG_NDEBUG 0
#define LOG_TAG "dup2SeldomUsedFd"
#include <utils/plat_log.h>

#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>

#include <dup2SeldomUsedFd.h>

#define FD_MIN (500)
#define FD_MAX (1000)
static int nCurUsedFd = -1;
static pthread_mutex_t gFdLock;

#define DUP2_MODE
//static void dup2SeldomUsedFdInit(void) __attribute__((constructor));
__attribute__((constructor)) static void dup2SeldomUsedFdInit(void)
{
    alogv("gFdLock init");
    int err = pthread_mutex_init(&gFdLock, NULL);
    if(err!=0)
    {
        aloge("fatal error! pthread mutex init fail!");
    }
}

__attribute__((destructor)) static void dup2SeldomUsedFdExit(void)
{
    alogv("gFdLock destroy");
    pthread_mutex_destroy(&gFdLock);
}

static int fd_is_valid(int fd)
{    
    //return fcntl(fd, F_GETFD) != -1 || errno != EBADF;
    return fcntl(fd, F_GETFD) != -1;
}

int dup2SeldomUsedFd(int nSrcFd)
{
    ERRORTYPE ret = SUCCESS;
#ifdef DUP2_MODE
    int nDstFd;
    pthread_mutex_lock(&gFdLock);
    if(-1 == nCurUsedFd)
    {
        nDstFd = FD_MIN;
    }
    else
    {
        nDstFd = nCurUsedFd + 1;
        if(nDstFd >= FD_MAX)
        {
            alogd("fdNum will return head.");
            nDstFd = FD_MIN;
        }
    }
    int bSelect = 0;
    for(int i=0; i<FD_MAX-FD_MIN; i++)
    {
        if(fd_is_valid(nDstFd))
        {
            alogd("dstFd[%d] is valid? change next", nDstFd);
            nDstFd++;
            if(nDstFd >= FD_MAX)
            {
                nDstFd = FD_MIN;
            }
        }
        else
        {
            bSelect = 1;
            if(nSrcFd == nDstFd)
            {
                aloge("fatal error! why dstFd[%d] == srcFd[%d]?", nDstFd, nSrcFd);
            }
            else
            {
                alogv("select dstFd[%d] to dup2", nDstFd);
            }
            break;
        }
    }
    
    if(bSelect)
    {
        int dup2Ret = dup2(nSrcFd, nDstFd);
        if(dup2Ret == nDstFd)
        {
            alogv("dup2 srcFd[%d]->dstFd[%d] success", nSrcFd, nDstFd);
            nCurUsedFd = nDstFd;
            ret = SUCCESS;
        }
        else
        {
            aloge("fatal error! dup2 srcFd[%d]->dstFd[%d] fail[%d]!", nSrcFd, nDstFd, dup2Ret);
            ret = ERR_COMMON_UNEXIST;
        }
    }
    else
    {
        aloge("fatal error! all fds [%d, %d) are used?", FD_MIN, FD_MAX);
        ret = ERR_COMMON_SYS_NOTREADY;
    }
    
    pthread_mutex_unlock(&gFdLock);
    if(SUCCESS == ret)
    {
        return nDstFd;
    }
    else
    {
        return -1;
    }
#else
    int nDstFd = dup(nSrcFd);
    if(nDstFd >= 0)
    {
        ret = SUCCESS;
    }
    else
    {
        aloge("fatal error! dup fd[%d] fail!", nSrcFd);
        ret = ERR_COMMON_UNEXIST;
    }
    if(SUCCESS == ret)
    {
        return nDstFd;
    }
    else
    {
        return -1;
    }
#endif
}

