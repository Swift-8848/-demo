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
#ifndef MCP_SERVER_H
#define MCP_SERVER_H

#include "cjson/cJSON.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CONFIG_IOT_PROTOCOL_MCP 1

typedef enum {
    kPropertyTypeBoolean,
    kPropertyTypeInteger,
    kPropertyTypeString
} PropertyType;

typedef struct {
    char* name;
    PropertyType type;
    union {
        bool bool_val;
        int int_val;
        char* str_val;
    } value;
    bool has_default;
    int min_value;
    int max_value;
    bool has_range;
} Property;

typedef struct {
    Property* properties;
    int count;
} PropertyList;

typedef struct McpTool McpTool;
typedef int (*ToolCallback)(PropertyList* args, int id, void* context, char** result);

struct McpTool {
    char* name;
    char* description;
    PropertyList properties;
    ToolCallback callback;
};

typedef struct {
    McpTool** tools;
    int tool_count;
	struct thread *tool_call_task;
    void* context;
	void* protocol;
} McpServer;

void McpServer_Init(McpServer* server, void* context, void* protocol);
void McpServer_DeInit(McpServer* server);

void McpServer_AddCommonTools(McpServer* server);
void McpServer_AddTool(McpServer* server, McpTool* tool);

void McpServer_ParseMessage(McpServer* server, cJSON* json);

void McpServer_ReplyResult_ToolCall(McpServer* server, int id, const char* result);
void McpServer_ReplyResult(McpServer* server, int id, const char* result);
void McpServer_ReplyError(McpServer* server, int id, const char* message);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif // MCP_SERVER_H
