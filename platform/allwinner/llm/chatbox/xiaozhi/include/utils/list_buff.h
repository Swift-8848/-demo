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
#ifndef __LIST_BUFF_H__
#define __LIST_BUFF_H__

#include <stdlib.h>
#include <string.h>


#ifdef __cplusplus
extern "C" {
#endif


enum buff_store_mode {
    BUFF_STORE_COPY,
    BUFF_STORE_REF
};


struct list_buff;

struct list_buff *list_buff_create(void);
void list_buff_destroy(struct list_buff *cache, void (*free_buff)(void *));
int list_buff_append(struct list_buff *cache, void *buff_data, unsigned int buff_len, enum buff_store_mode mode);
int list_buff_pop(struct list_buff *cache, void **buff_data, unsigned int *buff_len, int free_buff);
void list_buff_free_pop_buff(void *buff_data);
int list_buff_peek(struct list_buff *cache, void **buff_data, unsigned int *buff_len);
unsigned int list_buff_count(struct list_buff *cache);
unsigned int list_buff_total_len(struct list_buff *cache);
int list_buff_is_empty(struct list_buff *cache);
void list_buff_clear(struct list_buff *cache, void (*free_buff)(void *));
void list_buff_foreach(struct list_buff *cache,
                      void (*callback)(void *buff_data, unsigned int buff_len, void *user_data),
                      void *user_data);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __LIST_BUFF_H__ */
