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
#include "iot.h"
#include <stdio.h>
#include <stdlib.h>
#include "cJSON.h"
#include "iot.h"
#include "log.h"
#include "audio_codec.h"

thing_t* speaker = NULL;

void set_volume_invoke(void)
{
    if (speaker && speaker->methods && speaker->methods[0].params) {
        CHATBOX_DEBUG("SetVolume method invoked: %d\n", speaker->methods[0].params[0].value.number);
        audio_codec_set_output_volume((struct audio_codec *)audio_codec_get_handle(),
            speaker->methods[0].params[0].value.number);
    } else {
        CHATBOX_ERROR("set_volume_invoke, Invalid speaker or method parameters");
    }
}

static method_param_t set_volume_param = {
    .name = "volume",
    .required = 1,
    .type = VALUE_TYPE_NUMBER
};

static method_t speaker_methods[] = {
    {
        .name = "SetVolume",
        .params = &set_volume_param,
        .param_count = 1,
        .invoke = set_volume_invoke
    }
};
int things_speaker_init(void)
{
    speaker = thing_create("Speaker", speaker_methods, 1);
    if (!speaker) {
        CHATBOX_ERROR("things_speaker_init, Failed to create Speaker thing");
        return -1;
    }

    thing_register(speaker);
    return 0;
}

void things_speaker_deinit(void)
{
    if (speaker) {
        thing_unregister(speaker);
        thing_destroy(speaker);
        speaker = NULL;
    }
}