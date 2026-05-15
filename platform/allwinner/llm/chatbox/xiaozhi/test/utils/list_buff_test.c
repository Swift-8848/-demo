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
#include "list_buff.h"
#include <stdio.h>
#include <assert.h>

void print_packet(void *data, unsigned int len, void *user_data)
{
    printf("Packet[%s]: len=%u, data=%.*s\n",
           (const char *)user_data, len, len, (const char *)data);
}

void test_basic_operations()
{
    printf("=== Testing basic operations ===\n");
    struct list_buff *cache = list_buff_create();
    assert(cache);
    assert(list_buff_is_empty(cache));
    assert(list_buff_count(cache) == 0);

    // Test append and peek
    const char *pkt1 = "Packet1";
    assert(list_buff_append(cache, (void *)pkt1, strlen(pkt1), BUFF_STORE_REF) == 0);
    assert(!list_buff_is_empty(cache));
    assert(list_buff_count(cache) == 1);
    assert(list_buff_total_len(cache) == strlen(pkt1));

    void *data;
    unsigned int len;
    assert(list_buff_peek(cache, &data, &len) == 0);
    assert(data == pkt1);
    assert(len == strlen(pkt1));

    // Test pop
    assert(list_buff_pop(cache, &data, &len) == 0);
    assert(data == pkt1);
    assert(len == strlen(pkt1));
    assert(list_buff_is_empty(cache));

    // Test copy mode
    const char *pkt2 = "Packet2";
    assert(list_buff_append(cache, (void *)pkt2, strlen(pkt2), BUFF_STORE_COPY) == 0);
    assert(list_buff_peek(cache, &data, &len) == 0);
    assert(data != pkt2);  // Should be a copy
    assert(memcmp(data, pkt2, len) == 0);

    list_buff_destroy(cache, free);
    printf("Basic operations test passed!\n\n");
}

void test_foreach()
{
    printf("=== Testing foreach ===\n");
    struct list_buff *cache = list_buff_create();

    const char *packets[] = {"P1", "Packet2", "LongerPacket3"};
    for (int i = 0; i < 3; i++) {
        assert(list_buff_append(cache, (void *)packets[i], strlen(packets[i]), 
                              i % 2 ? BUFF_STORE_REF : BUFF_STORE_COPY) == 0);
    }

    printf("All packets in cache:\n");
    list_buff_foreach(cache, print_packet, "Test");

    assert(list_buff_count(cache) == 3);
    list_buff_destroy(cache, free);
    printf("Foreach test passed!\n\n");
}

void test_clear()
{
    printf("=== Testing clear ===\n");
    struct list_buff *cache = list_buff_create();

    // Add both ref and copy packets
    char *pkt1 = strdup("DynamicPacket1");
    const char *pkt2 = "StaticPacket2";

    assert(list_buff_append(cache, pkt1, strlen(pkt1), BUFF_STORE_COPY) == 0);
    assert(list_buff_append(cache, (void *)pkt2, strlen(pkt2), BUFF_STORE_REF) == 0);

    // Clear should free copied packets but not referenced ones
    list_buff_clear(cache, free);
    assert(list_buff_is_empty(cache));

    // pkt1 was copied so original can be freed
    free(pkt1);

    list_buff_destroy(cache, free);
    printf("Clear test passed!\n\n");
}

int main()
{
    test_basic_operations();
    test_foreach();
    test_clear();
    printf("All tests passed!\n");
    return 0;
}
