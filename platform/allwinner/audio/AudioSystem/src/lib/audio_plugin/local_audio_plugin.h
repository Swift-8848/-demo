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
#ifndef __LOCAL_AUDIO_PLUGIN_H
#define __LOCAL_AUDIO_PLUGIN_H

#include <assert.h>
#include <list.h>
#include <errno.h>
#include <stdbool.h>

#include "AudioBase.h"
#include "config.h"

#define SVP_STEP_MAX 	(20)

#define MIXER_CONTROL_CARD_NUM_MAX	(2)
#define MIXER_CONTROL_NUM_MAX 	(20)
#define MIXER_CONTROL_NAME_MAX	(32)

struct softvol_point {
	uint16_t	index;	/* volume index */
	int16_t		dB;     /* volume dB */
	/*uint32_t	value;  [> volume value <]*/
};

#ifdef ENABLE_PARSE_PARAMS

extern struct as_plugin_config_params g_as_plugin_config_params;

struct aplugin_softvol_params {
	struct softvol_point softvol_point_params[SVP_STEP_MAX];
	int32_t		stream_num;
};

struct aplugin_mixer_control_params {
	char playback_control_name[MIXER_CONTROL_NUM_MAX][MIXER_CONTROL_NAME_MAX];
	int32_t pb_control_val[MIXER_CONTROL_NUM_MAX];
	int32_t pb_control_num;
	char capture_control_name[MIXER_CONTROL_NUM_MAX][MIXER_CONTROL_NAME_MAX];
	int32_t cap_control_val[MIXER_CONTROL_NUM_MAX];
	int32_t cap_control_num;
};

struct as_plugin_config_params {
	struct aplugin_softvol_params *softvol_params;
	struct aplugin_mixer_control_params *mixer_control_params;
	void *root_params;
	int32_t mixer_ctl_card_num;
};


void *as_plugin_params_init(const char *prefix, struct as_plugin_config_params *params, int index);
int as_plugin_params_open(struct as_plugin_config_params *params);
void as_plugin_params_close(struct as_plugin_config_params *params);

#endif


#endif /* __LOCAL_AUDIO_PLUGIN_H */
