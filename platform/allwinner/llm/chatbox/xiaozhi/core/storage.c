/*
 * Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
 *
 * Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
 * the people's Republic of China and other countries.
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
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <log.h>
#include "storage.h"

struct storage {
    int fd;
    uint8_t enabled;
    const char *path;
};
struct storage *audio_storage_init(const char *path)
{
    if (!path || *path == '\0') {
        CHATBOX_ERROR("Invalid file path");
        return NULL;
    }

    struct storage *s = malloc(sizeof(struct storage));
    if (!s) {
        CHATBOX_ERROR("Memory allocation failed");
        return NULL;
    }

    s->fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_SYNC, 0644);
    if (s->fd < 0) {
        CHATBOX_ERROR("Failed to open %s: %s", path, strerror(errno));
        free(s);
        return NULL;
    }

    s->path = path;
    s->enabled = 0; 
    CHATBOX_INFO("Storage initialized for %s", path);
    return s;
}

void storage_deinit(struct storage *storage)
{
    if (!storage) return;

    if (storage->fd >= 0) {
        close(storage->fd);
        CHATBOX_DEBUG("File descriptor %d closed", storage->fd);
    }

    free(storage);
    CHATBOX_INFO("Storage deinitialized");
}

void storage_enable(struct storage *storage, uint8_t enable)
{
    if (!storage) return;

    storage->enabled = enable ? 1 : 0;
    CHATBOX_INFO("Storage %s", enable ? "ENABLED" : "DISABLED");

    if (!enable) {
        close(storage->fd);
        storage->fd = -1;
    }

    if (enable && storage->fd < 0) {
        storage->fd = open(storage->path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (storage->fd < 0) {
            CHATBOX_ERROR("Failed to open %s: %s", storage->path, strerror(errno));
            return;
        }
    }
}

int storage_write(struct storage *storage, void *data, size_t size)
{
    if (!storage || !data || size == 0) {
        CHATBOX_ERROR("Invalid parameters");
        return -EINVAL;
    }

    if (!storage->enabled || storage->fd < 0) {
        return -EBADF;
    }

    ssize_t written = write(storage->fd, data, size);

    if (written < 0) {
        CHATBOX_ERROR("Write error: %s", strerror(errno));
        return -errno;
    }

    if ((size_t)written != size) {
        CHATBOX_WARNG("Partial write: %zd/%zu bytes", written, size);
        return -EIO;
    }

    return 0;
}
