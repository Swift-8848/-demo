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

//#define LOG_NDEBUG 0
#define LOG_TAG "FsWriteDirect"
#include <utils/plat_log.h>

#include <stdlib.h>
#include <errno.h>
#include <string.h>

#include <FsWriter.h>
//#include <ConfigOption.h>

typedef struct tag_FsDirectContext
{
//    FILE        *mpFile;
//    int         mFd;
    struct cdx_stream_info *mpStream;
} FsDirectContext;

static ssize_t FsDirectWrite(FsWriter *thiz, const char *buf, size_t size)
{
    FsDirectContext *pCtx = (FsDirectContext*)thiz->mPriv;
    return fileWriter(pCtx->mpStream, buf, size);
}

static int FsDirectSeek(FsWriter *thiz, int64_t nOffset, int fromWhere)
{
    FsDirectContext *pCtx = (FsDirectContext*)thiz->mPriv;
    int ret;
    thiz->fsFlush(thiz);
    ret = pCtx->mpStream->seek(pCtx->mpStream, nOffset, fromWhere);
    return ret;
}

static int64_t FsDirectTell(FsWriter *thiz)
{
    FsDirectContext *pCtx = (FsDirectContext*)thiz->mPriv;
    int64_t nFilePos;
    thiz->fsFlush(thiz);
    nFilePos = pCtx->mpStream->tell(pCtx->mpStream);
    return nFilePos;
}

static int FsDirectTruncate(FsWriter *thiz, int64_t nLength)
{
    int ret;
    FsDirectContext *pCtx = (FsDirectContext*)thiz->mPriv;
    thiz->fsFlush(thiz);
    ret = pCtx->mpStream->truncate(pCtx->mpStream, nLength);
    return ret;
}

static int FsDirectFlush(FsWriter *thiz)
{
	return 0;
}

FsWriter *initFsDirectWrite(struct cdx_stream_info *pStream)
{
    FsWriter *pFsWriter = (FsWriter*)malloc(sizeof(FsWriter));
	if (NULL == pFsWriter) {
        aloge("Failed to alloc FsWriter(%s)", strerror(errno));
		return NULL;
	}
    memset(pFsWriter, 0, sizeof(FsWriter));

    FsDirectContext *pContext = (FsDirectContext*)malloc(sizeof(FsDirectContext));
	if (NULL == pContext) {
        aloge("Failed to alloc FsDirectContext(%s)", strerror(errno));
        free(pFsWriter);
		return NULL;
	}
    memset(pContext, 0, sizeof(FsDirectContext));

    pContext->mpStream = pStream;
	pFsWriter->fsWrite = FsDirectWrite;
    pFsWriter->fsSeek = FsDirectSeek;
    pFsWriter->fsTell = FsDirectTell;
    pFsWriter->fsTruncate = FsDirectTruncate;
	pFsWriter->fsFlush = FsDirectFlush;
	pFsWriter->mMode = FSWRITEMODE_DIRECT;
    pFsWriter->mPriv = (void*)pContext;
    return pFsWriter;
}

int deinitFsDirectWrite(FsWriter *pFsWriter)
{
	if (NULL == pFsWriter) {
        aloge("pFsWriter is NULL!!");
		return -1;
	}
	FsDirectContext *pContext = (FsDirectContext*)pFsWriter->mPriv;
	free(pContext);
	free(pFsWriter);
	return 0;
}
