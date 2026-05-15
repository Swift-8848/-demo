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
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "mcp_server.h"
#include "task.h"
#include "log.h"
#include "cjson/cJSON.h"
#include "protocol.h"
#include "camera.h"

#define TAG "MCP"
#define MAX_RESPONSE_SIZE 8000

static char* McpTool_ToJSON(const McpTool* tool);
static void ParseCapabilities(McpServer* server, cJSON* capabilities);
static void McpServer_GetToolsList(McpServer* server, int id, const char* cursor);
static void McpServer_DoToolCall(McpServer* server, int id, const char* tool_name, cJSON* tool_args);

void McpServer_Init(McpServer* server, void* context, void* protocol)
{
    memset(server, 0, sizeof(McpServer));
    server->context = context;
    server->protocol = protocol;
    server->tools = NULL;
    server->tool_count = 0;
    server->tool_call_task = NULL;
}

void McpServer_DeInit(McpServer* server)
{
    memset(server, 0, sizeof(McpServer));
	return ;
}

void McpServer_AddCommonTools(McpServer* server)
{

	return ;
}

void McpServer_AddTool(McpServer* server, McpTool* tool)
{
    for (int i = 0; i < server->tool_count; i++) {
        if (strcmp(server->tools[i]->name, tool->name) == 0) {
            CHATBOX_WARNG("Tool %s already exists\n", tool->name);
            return;
        }
    }

    McpTool** new_tools = realloc(server->tools, (server->tool_count + 1) * sizeof(McpTool*));
    if (!new_tools) {
        CHATBOX_ERROR("Memory allocation failed for tools.\n");
        return;
    }

    server->tools = new_tools;
    server->tools[server->tool_count++] = tool;
    CHATBOX_INFO("Added tool: %s\n", tool->name);
}

static void ToolCallTask(void* pvParams)
{
    typedef struct {
        McpServer* server;
        int id;
        McpTool* tool;
        PropertyList* args;
    } TaskParams;

    TaskParams* params = (TaskParams*)pvParams;
    char* result = NULL;

    if (params->tool->callback)
        params->tool->callback(params->args, params->id, params->server->context, &result);
    else
        CHATBOX_INFO("tool cb is NULL!\n");

    if (result) {
        McpServer_ReplyResult_ToolCall(params->server, params->id, result);
    }

    for (int i = 0; i < params->args->count; i++) {
        if (params->args->properties[i].type == kPropertyTypeString && 
            params->args->properties[i].value.str_val) {
            free(params->args->properties[i].value.str_val);
        }
    }

    free(params->args->properties);
    free(params->args);
    free(params);

	thread_stop_ex(params->server->tool_call_task, 1);

	return ;
}

static void McpServer_DoToolCall(McpServer* server, int id, const char* tool_name, cJSON* tool_args)
{
    McpTool* tool = NULL;
    for (int i = 0; i < server->tool_count; i++) {
        if (strcmp(server->tools[i]->name, tool_name) == 0) {
            tool = server->tools[i];
            break;
        }
    }

    if (!tool) {
        CHATBOX_ERROR("Unknown tool: %s\n", tool_name);
        McpServer_ReplyError(server, id, "Unknown tool");
        return;
    }

    PropertyList* args = malloc(sizeof(PropertyList));
    if (!args) {
        CHATBOX_ERROR("Memory allocation failed for arguments.\n");
        McpServer_ReplyError(server, id, "Internal error");
        return;
    }

    args->count = tool->properties.count;
    args->properties = malloc(args->count * sizeof(Property));
    if (!args->properties) {
        free(args);
        CHATBOX_ERROR("Memory allocation failed for properties.\n");
        McpServer_ReplyError(server, id, "Internal error");
        return;
    }

    for (int i = 0; i < args->count; i++) {
        args->properties[i] = tool->properties.properties[i];
        cJSON* arg_val = cJSON_GetObjectItem(tool_args, args->properties[i].name);
        if (arg_val) {
            switch (args->properties[i].type) {
                case kPropertyTypeBoolean:
                    args->properties[i].value.bool_val = cJSON_IsTrue(arg_val);
                    break;
                case kPropertyTypeInteger: {
                    int val = arg_val->valueint;
                    if (args->properties[i].has_range && 
                        (val < args->properties[i].min_value || val > args->properties[i].max_value)) {
                        CHATBOX_ERROR("Argument %s out of range.\n", args->properties[i].name);
                        McpServer_ReplyError(server, id, "Argument out of range");
                        goto cleanup;
                    }
                    args->properties[i].value.int_val = val;
                    break;
                }
                case kPropertyTypeString:
                    args->properties[i].value.str_val = strdup(arg_val->valuestring);
                    if (!args->properties[i].value.str_val) {
                        CHATBOX_ERROR("Memory allocation failed for string argument.\n");
                        McpServer_ReplyError(server, id, "Internal error");
                        goto cleanup;
                    }
                    break;
            }
        } else if (!args->properties[i].has_default) {
            CHATBOX_ERROR("Missing required argument: %s.\n", args->properties[i].name);
            McpServer_ReplyError(server, id, "Missing required argument");
            goto cleanup;
        }
    }

    typedef struct {
        McpServer* server;
        int id;
        McpTool* tool;
        PropertyList* args;
    } TaskParams;

    TaskParams* params = malloc(sizeof(TaskParams));
    if (!params) {
        CHATBOX_ERROR("Memory allocation failed for task params.\n");
        goto cleanup;
    }

    params->server = server;
    params->id = id;
    params->tool = tool;
    params->args = args;

	server->tool_call_task = thread_create_ex(ToolCallTask, (void *)params, "tool_call", 5120, 18, 1);
    if (server->tool_call_task == NULL) {
        CHATBOX_ERROR("Failed to create tool call task.\n");
        free(params);
        goto cleanup;
    }
    CHATBOX_INFO("create tool call task successfully.\n");

    return;

cleanup:
    for (int i = 0; i < args->count; i++) {
        if (args->properties[i].type == kPropertyTypeString && args->properties[i].value.str_val) {
            free(args->properties[i].value.str_val);
        }
    }
    free(args->properties);
    free(args);
}

static void McpServer_GetToolsList(McpServer* server, int id, const char* cursor)
{
    cJSON* response = cJSON_CreateObject();
    cJSON* tools_array = cJSON_CreateArray();

    bool found_cursor = !cursor || strlen(cursor) == 0;
    char* next_cursor = NULL;
    size_t total_len = 100;

    for (int i = 0; i < server->tool_count; i++) {
        McpTool* tool = server->tools[i];

        if (!found_cursor) {
            if (strcmp(tool->name, cursor) == 0) {
                found_cursor = true;
            } else {
                continue;
            }
        }

        char* tool_json = McpTool_ToJSON(tool);
        size_t tool_len = tool_json ? strlen(tool_json) : 0;

        if (total_len + tool_len + 50 > MAX_RESPONSE_SIZE) {
            next_cursor = strdup(tool->name);
            free(tool_json);
            break;
        }

        cJSON* tool_item = cJSON_Parse(tool_json);
        if (tool_item) {
            cJSON_AddItemToArray(tools_array, tool_item);
            total_len += tool_len;
        }
        free(tool_json);
    }

    cJSON_AddItemToObject(response, "tools", tools_array);
    if (next_cursor) {
        cJSON_AddStringToObject(response, "nextCursor", next_cursor);
        free(next_cursor);
    }

    char* response_str = cJSON_PrintUnformatted(response);
    McpServer_ReplyResult(server, id, response_str);
    free(response_str);
    cJSON_Delete(response);
}

void McpServer_ReplyResult(McpServer* server, int id, const char* result)
{
    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "jsonrpc", "2.0");
    cJSON_AddNumberToObject(json, "id", id);
    cJSON_AddRawToObject(json, "result", result);

    char* msg = cJSON_PrintUnformatted(json);

    CHATBOX_INFO("Response: %s\n", msg);

	protocol_send_mcp_message((protocol_t *)server->protocol, msg);

    free(msg);
    cJSON_Delete(json);
}

void McpServer_ReplyResult_ToolCall(McpServer* server, int id, const char* result)
{
    cJSON* result_item = cJSON_Parse(result);
    if (!result_item) {
        CHATBOX_ERROR("failed to parse result: %s\n", result);
        return ;
    }

    if (cJSON_IsObject(result_item)) {
        cJSON_AddStringToObject(result_item, "type", "text");
    } else {
        CHATBOX_ERROR("result is not a cjson object. result: %s\n", result);
        return ;
    }

    cJSON* content_ary = cJSON_CreateArray();
    cJSON_AddItemToArray(content_ary, result_item);

    cJSON* result_obj = cJSON_CreateObject();
    cJSON_AddItemToObject(result_obj, "content", content_ary);
    cJSON_AddBoolToObject(result_obj, "isError", false);

    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "jsonrpc", "2.0");
    cJSON_AddNumberToObject(json, "id", id);
    cJSON_AddItemToObject(json, "result", result_obj);

    char* msg = cJSON_PrintUnformatted(json);

    CHATBOX_INFO("Response: %s\n", msg);

	protocol_send_mcp_message((protocol_t *)server->protocol, msg);

    free(msg);
    cJSON_Delete(json);
}

void McpServer_ReplyError(McpServer* server, int id, const char* message)
{
    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "jsonrpc", "2.0");
    cJSON_AddNumberToObject(json, "id", id);

    cJSON* error = cJSON_CreateObject();
    cJSON_AddStringToObject(error, "message", message);
    cJSON_AddItemToObject(json, "error", error);

    char* msg = cJSON_PrintUnformatted(json);

    CHATBOX_ERROR("Error response: %s\n", msg);

	protocol_send_mcp_message((protocol_t *)server->protocol, msg);

    free(msg);
    cJSON_Delete(json);
}

static char* McpTool_ToJSON(const McpTool* tool)
{
    cJSON* json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "name", tool->name);
    cJSON_AddStringToObject(json, "description", tool->description);

    cJSON* input_schema = cJSON_CreateObject();
    cJSON_AddStringToObject(input_schema, "type", "object");

    cJSON* properties = cJSON_CreateObject();
    for (int i = 0; i < tool->properties.count; i++) {
        const Property* prop = &tool->properties.properties[i];
        cJSON* prop_json = cJSON_CreateObject();

        switch (prop->type) {
            case kPropertyTypeBoolean:
                cJSON_AddStringToObject(prop_json, "type", "boolean");
                if (prop->has_default) {
                    cJSON_AddBoolToObject(prop_json, "default", prop->value.bool_val);
                }
                break;
            case kPropertyTypeInteger:
                cJSON_AddStringToObject(prop_json, "type", "integer");
                if (prop->has_default) {
                    cJSON_AddNumberToObject(prop_json, "default", prop->value.int_val);
                }
                if (prop->has_range) {
                    cJSON_AddNumberToObject(prop_json, "minimum", prop->min_value);
                    cJSON_AddNumberToObject(prop_json, "maximum", prop->max_value);
                }
                break;
            case kPropertyTypeString:
                cJSON_AddStringToObject(prop_json, "type", "string");
                if (prop->has_default && prop->value.str_val) {
                    cJSON_AddStringToObject(prop_json, "default", prop->value.str_val);
                }
                break;
        }

        cJSON_AddItemToObject(properties, prop->name, prop_json);
    }
    cJSON_AddItemToObject(input_schema, "properties", properties);

    cJSON* required = cJSON_CreateArray();
    for (int i = 0; i < tool->properties.count; i++) {
        if (!tool->properties.properties[i].has_default) {
            cJSON_AddItemToArray(required, 
                cJSON_CreateString(tool->properties.properties[i].name));
        }
    }
    if (cJSON_GetArraySize(required) > 0) {
        cJSON_AddItemToObject(input_schema, "required", required);
    } else {
        cJSON_Delete(required);
    }

    cJSON_AddItemToObject(json, "inputSchema", input_schema);

    char* json_str = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    return json_str;
}

static void ParseCapabilities(McpServer* server, cJSON* capabilities)
{
    cJSON* vision = cJSON_GetObjectItem(capabilities, "vision");
    if (cJSON_IsObject(vision)) {
        cJSON* url = cJSON_GetObjectItem(vision, "url");
        cJSON* token = cJSON_GetObjectItem(vision, "token");

        if (cJSON_IsString(url)) {
            CHATBOX_INFO("Vision service URL: %s\n", url->valuestring);
        } else {
            CHATBOX_ERROR("Vision service URL is not a string\n");
            return ;
        }

        if (cJSON_IsString(token)) {
            CHATBOX_INFO("Vision service TOKEN: %s\n", token->valuestring);
        } else {
            CHATBOX_ERROR("Vision service TOKEN is not a string\n");
            return ;
        }

        if (camera_set_explain_url(url->valuestring, token->valuestring)) {
            CHATBOX_ERROR("setting URL/TOKEN failed.\n");
            return ;
        }
    }
}

static int McpServer_process_notification(cJSON* json)
{


	return 0;
}

static void McpServer_ParseJSON(McpServer* server, cJSON* json)
{
    cJSON* version = cJSON_GetObjectItem(json, "jsonrpc");
    if (!version || !cJSON_IsString(version) || strcmp(version->valuestring, "2.0") != 0) {
        CHATBOX_ERROR("Invalid JSON-RPC version.\n");
        McpServer_ReplyError(server, -1, "Invalid JSON-RPC version");
        return;
    }

    cJSON* method = cJSON_GetObjectItem(json, "method");
    if (!method || !cJSON_IsString(method)) {
		CHATBOX_ERROR("Missing method.\n");
        return;
    }
    const char* method_name = method->valuestring;

	if (strstr(method_name, "notifications")) {
		McpServer_process_notification(json);
		return;
	}

    cJSON* id = cJSON_GetObjectItem(json, "id");
    if (!id || !cJSON_IsNumber(id)) {
        CHATBOX_ERROR("Missing or invalid ID.\n");
        return;
    }
    int msg_id = id->valueint;

    cJSON* params = cJSON_GetObjectItem(json, "params");

    if (strcmp(method_name, "initialize") == 0) {
        if (params && cJSON_IsObject(params)) {
            cJSON* capabilities = cJSON_GetObjectItem(params, "capabilities");
            if (capabilities && cJSON_IsObject(capabilities)) {
                ParseCapabilities(server, capabilities);
            }
        }

        cJSON* response = cJSON_CreateObject();
        cJSON_AddStringToObject(response, "protocolVersion", "2024-11-05");

        cJSON* capabilities = cJSON_CreateObject();

        cJSON* tools = cJSON_CreateObject();
        cJSON_AddItemToObject(capabilities, "tools", tools);

        cJSON_AddItemToObject(response, "capabilities", capabilities);

        cJSON* server_info = cJSON_CreateObject();
#define BOARD_NAME "00a"
        cJSON_AddStringToObject(server_info, "name", BOARD_NAME);
        cJSON_AddStringToObject(server_info, "version", "1.0.0");
        cJSON_AddItemToObject(response, "serverInfo", server_info);

        char* response_str = cJSON_PrintUnformatted(response);
        McpServer_ReplyResult(server, msg_id, response_str);
        free(response_str);
        cJSON_Delete(response);
    } else if (strcmp(method_name, "tools/list") == 0) {
        char* cursor = NULL;
        if (params && cJSON_IsObject(params)) {
            cJSON* cursor_json = cJSON_GetObjectItem(params, "cursor");
            if (cursor_json && cJSON_IsString(cursor_json)) {
                cursor = cursor_json->valuestring;
            }
        }
        McpServer_GetToolsList(server, msg_id, cursor);
    } else if (strcmp(method_name, "tools/call") == 0) {
        if (!params || !cJSON_IsObject(params)) {
            McpServer_ReplyError(server, msg_id, "Invalid parameters");
            return;
        }

        cJSON* tool_name = cJSON_GetObjectItem(params, "name");
        if (!tool_name || !cJSON_IsString(tool_name)) {
            McpServer_ReplyError(server, msg_id, "Missing tool name");
            return;
        }

        cJSON* tool_args = cJSON_GetObjectItem(params, "arguments");
        McpServer_DoToolCall(server, msg_id, tool_name->valuestring, 
                           tool_args ? tool_args : cJSON_CreateObject());
    } else {
        CHATBOX_ERROR("Unknown method: %s.\n", method_name);
        McpServer_ReplyError(server, msg_id, "Method not implemented");
    }
}

void McpServer_ParseMessage(McpServer* server, cJSON* json)
{
    if (!json) {
        CHATBOX_ERROR("parse failed! json is NULL.\n");
        return ;
    }
    McpServer_ParseJSON(server, json);
}

