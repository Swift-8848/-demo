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
#include <stdlib.h>
#include <string.h>
#include "ringbuffer.h"
#include "mutex.h"

struct ringbuff *ringbuff_init(uint32_t size)
{
    struct ringbuff *rb = malloc(sizeof(*rb));
    if (!rb) return NULL;

    rb->buffer = malloc(size);
    if (!rb->buffer) {
        free(rb);
        return NULL;
    }

    rb->lock = mutex_init();
    if (!rb->lock) {
        free(rb->buffer);
        free(rb);
        return NULL;
    }

    rb->size = size;
    rb->read_pos = 0;
    rb->write_pos = 0;
    rb->data_len = 0;
    return rb;
}

void ringbuff_deinit(struct ringbuff *rb)
{
    if (!rb) return;

    mutex_deinit(rb->lock);
    free(rb->buffer);
    free(rb);
}

static uint32_t get_free_space(struct ringbuff *rb)
{
    return rb->size - rb->data_len;
}

int ringbuff_write(struct ringbuff *rb, const uint8_t *data, uint32_t len)
{
    if (!rb || !data) return -1;

    mutex_lock(rb->lock);

    uint32_t free_space = get_free_space(rb);
    len = (len > free_space) ? free_space : len;
    if (len == 0) {
        mutex_unlock(rb->lock);
        return 0;
    }

    uint32_t first_chunk = rb->size - rb->write_pos;
    if (first_chunk > len) {
        first_chunk = len;
    }

    memcpy(rb->buffer + rb->write_pos, data, first_chunk);
    if (len > first_chunk) {
        memcpy(rb->buffer, data + first_chunk, len - first_chunk);
    }

    rb->write_pos = (rb->write_pos + len) % rb->size;
    rb->data_len += len;

    mutex_unlock(rb->lock);
    return len;
}

int ringbuff_read(struct ringbuff *rb, uint8_t *data, uint32_t len)
{
    if (!rb || !data) return -1;

    mutex_lock(rb->lock);
    len = (len > rb->data_len) ? rb->data_len : len;

    if (len == 0) {
        mutex_unlock(rb->lock);
        return 0;
    }

    uint32_t first_chunk = rb->size - rb->read_pos;
    if (first_chunk > len) {
        first_chunk = len;
    }

    memcpy(data, rb->buffer + rb->read_pos, first_chunk);
    if (len > first_chunk) {
        memcpy(data + first_chunk, rb->buffer, len - first_chunk);
    }

    rb->read_pos = (rb->read_pos + len) % rb->size;
    rb->data_len -= len;

    mutex_unlock(rb->lock);
    return len;
}

int ringbuff_reset(struct ringbuff *rb)
{
    if (!rb) return -1;

    mutex_lock(rb->lock);

    rb->read_pos = 0;
    rb->write_pos = 0;
    rb->data_len = 0;
    memset(rb->buffer, 0, rb->size);

    mutex_unlock(rb->lock);
    return 0;
}

uint32_t ringbuff_available(struct ringbuff *rb)
{
    if (!rb) return 0;

    mutex_lock(rb->lock);
    uint32_t available = rb->data_len;
    mutex_unlock(rb->lock);

    return available;
}
