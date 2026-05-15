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
#include "Utils.h"
#include "BurnNandBoot.h"
#include "BurnSpinor.h"
#include "BurnSdBoot.h"

int OTA_burnboot0(const char *img_path)
{
    int ret;
    BufferExtractCookie cookie;
    if (getBufferExtractCookieOfFile(img_path, &cookie) < 0) {
        ob_error("getBufferExtractCookieOfFile failed\n");
        return -1;
    }

    initInfo();

    switch (getFlashType()) {
    case FLASH_TYPE_UNKNOW:
        ob_error("getFlashType failed\n");
        ret = -1;
        break;
    case FLASH_TYPE_NOR:
        ret = burnSpinorBoot0(&cookie);
        break;
    case FLASH_TYPE_NAND:
    case FLASH_TYPE_SPINAND:
        ret = burnNandBoot0(&cookie);
        break;
    default:
        ret = burnSdBoot0(&cookie);
        break;
    }

    freeCookie(&cookie);
    return ret;
}

int OTA_burnuboot(const char *img_path)
{
    int ret;
    BufferExtractCookie cookie;
    if (getBufferExtractCookieOfFile(img_path, &cookie) < 0) {
        ob_error("getBufferExtractCookieOfFile failed\n");
        return -1;
    }

    initInfo();

    switch (getFlashType()) {
    case FLASH_TYPE_UNKNOW:
        ob_error("getFlashType failed\n");
        ret = -1;
        break;
    case FLASH_TYPE_NOR:
        ret = burnSpinorUboot(&cookie);
        break;
    case FLASH_TYPE_NAND:
    case FLASH_TYPE_SPINAND:
        ret = burnNandUboot(&cookie);
        break;
    default:
        ret = burnSdUboot(&cookie);
        break;
    }

    freeCookie(&cookie);
    return ret;
}

#if defined(OTA_BURNKERNEL)
int OTA_burnboot(const char *img_path)
{
    int ret;
    BufferExtractCookie cookie;
    if (getBufferExtractCookieOfFile(img_path, &cookie) < 0) {
        ob_error("getBufferExtractCookieOfFile failed\n");
        return -1;
    }

    initInfo();

    switch (getFlashType()) {
    case FLASH_TYPE_UNKNOW:
        ob_error("getFlashType failed\n");
        ret = -1;
        break;
    case FLASH_TYPE_SPINAND:
        ret = burnNandBoot(&cookie);
        break;
    default:
        ob_error("Just support spi-nand now\n");
        break;
    }

    freeCookie(&cookie);
    return ret;
}

int OTA_burnboot_backup(const char *img_path)
{
    int ret;
    BufferExtractCookie cookie;
    if (getBufferExtractCookieOfFile(img_path, &cookie) < 0) {
        ob_error("getBufferExtractCookieOfFile failed\n");
        return -1;
    }

    initInfo();

    switch (getFlashType()) {
    case FLASH_TYPE_UNKNOW:
        ob_error("getFlashType failed\n");
        ret = -1;
        break;
    case FLASH_TYPE_SPINAND:
        ret = burnNandBoot_backup(&cookie);
        break;
    default:
        ob_error("Just support spi-nand now\n");
        break;
    }

    freeCookie(&cookie);
    return ret;
}
#endif
