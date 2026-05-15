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
#ifndef __CLOUD_LM_H
#define __CLOUD_LM_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LLM_OK = 0,
    LLM_ERROR_INVALID_PARAM,
    LLM_ERROR_MEMORY,
    LLM_ERROR_INIT_FAILED,
    LLM_ERROR_LOAD_MODEL,
    LLM_ERROR_INFERENCE,
    LLM_ERROR_UNSUPPORTED,
	LLM_ERROR_CONNECT
} lm_error;

typedef struct {
	const char *url;
	const char *model;
	const char *api_key;
} lm_config;

typedef enum {
	LM_PROMPT_IMG_RAW,
	LM_PROMPT_IMG_URL,
} lm_prompt_img_data;

typedef enum {
	LM_PROMPT_PNG,
	LM_PROMPT_JPEG,
	LM_PROMPT_WEBP,
} lm_prompt_img_format;

typedef struct {
	union {
		unsigned char *raw;
		char *url;
	} data;
	int data_len;
	lm_prompt_img_data type;
	lm_prompt_img_format format;
} prompt_image;

typedef struct {
	char *content;
	prompt_image *img;
} lm_prompt;

typedef void* lm_handle;

typedef int (*lm_outputcallback)(char* token, void* user_data);

int lm_init(lm_config *config, lm_handle *handle);

int lm_generate(lm_handle handle, lm_prompt *prompt, lm_outputcallback cb, void *user_data);

void lm_free(lm_handle handle);

#ifdef __cplusplus
}
#endif

#endif /* __CLOUD_LM_H */
