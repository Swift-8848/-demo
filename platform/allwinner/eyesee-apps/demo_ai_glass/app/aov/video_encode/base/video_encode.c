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
#include <string.h>

#include "include/video_encode.h"
#include "../../utils/include/debug.h"

extern const struct video_encode_ops video_encode_rt_media_ops;

int video_encode_start(struct video_encode *video_encode, struct video_encode_config *config)
{
    return video_encode->ops->start(video_encode, config);
}

int video_encode_stop(struct video_encode *video_encode)
{
    return video_encode->ops->stop(video_encode);
}

int video_encode_put_frame(struct video_encode * video_encode, struct video_encode_frame * frame)
{
    return video_encode->ops->put_frame(video_encode, frame);
}

int video_encode_get_frame(struct video_encode *video_encode, struct video_encode_frame *frame)
{
    return video_encode->ops->get_frame(video_encode, frame);
}

int video_encode_release_frame(struct video_encode *video_encode, struct video_encode_frame *frame)
{
    return video_encode->ops->release_frame(video_encode, frame);
}

struct video_encode *video_encode_create(enum video_encode_type video_encode_type)
{
    struct video_encode *video_encode = malloc(sizeof(struct video_encode));
    if (!video_encode)
        loge("create video source fail!\n");
    memset(video_encode, 0, sizeof(*video_encode));

    switch (video_encode_type) {
    case VIDEO_ENCODE_TYPE_RT_MEDIA:
        video_encode->ops = &video_encode_rt_media_ops;
        break;
    default:
        loge("unsupport video_encode_type 0x%x", video_encode_type);
        return NULL;
    };
    video_encode->ops->create((void *)video_encode);

    return video_encode;
}

void video_encode_destroy(struct video_encode *video_encode)
{
    if (!video_encode)
        return;
    if (video_encode->ops) {
        video_encode->ops->destroy((void *)video_encode);
    }
    free(video_encode);
}

void video_encode_get_motion_search_result(struct video_encode *video_encode, struct motion_search_result *result)
{
    return video_encode->ops->get_motion_search_result(video_encode, result);
}

int video_encode_request_idr(struct video_encode *video_encode)
{
    return video_encode->ops->request_idr(video_encode);
}

int video_encode_pause(struct video_encode *video_encode, int flag)
{
    return video_encode->ops->pause(video_encode, flag);
}

int video_encode_get_spspps_info(struct video_encode *video_encode, struct video_encode_spspps_info *info)
{
    return video_encode->ops->get_spspps_info(video_encode, info);
}

int video_encode_set_osd(struct video_encode *video_encode, void *bmp)
{
    return video_encode->ops->set_osd(video_encode, bmp);
}

int video_encode_set_sharp_param(struct video_encode *video_encode, void *param)
{
    return video_encode->ops->set_sharp_param(video_encode, param);
}
