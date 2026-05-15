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
#include <cJSON.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "log.h"

static thing_t** registered_things = NULL;
static int registered_thing_count = 0;

thing_t* thing_create(const char* name, method_t* methods, int method_count) 
{
    if (!name || !methods || method_count <= 0) {
        CHATBOX_ERROR("thing_create""Invalid input");
        return NULL;
    }

    thing_t* thing = (thing_t*)malloc(sizeof(thing_t));
    if (!thing) {
        CHATBOX_ERROR("thing_create""Memory allocation failed");
        return NULL;
    }

    thing->name = name;
    thing->methods = methods;
    thing->method_count = method_count;
    return thing;
}
void thing_destroy(const thing_t* thing)
{
    if (!thing) {
        CHATBOX_ERROR("thing_destroy""Invalid thing");
        return;
    }

    for (int i = 0; i < thing->method_count; i++) {
        free(thing->methods[i].params);
    }

    free(thing->methods);

    free((void*)thing);
}
void thing_register(const thing_t* thing)
{
    if (!thing) {
        CHATBOX_ERROR("thing_register""Invalid thing");
        return;
    }

    thing_t **registered_things_new = (thing_t**)realloc(registered_things, (registered_thing_count + 1) * sizeof(thing_t*));
    if (registered_things_new == NULL) {
        CHATBOX_ERROR("thing_register""Memory allocation failed");
        free(registered_things);
    }
    registered_things = registered_things_new;

    registered_things[registered_thing_count] = (thing_t*)thing;
    registered_thing_count++;
}

void thing_unregister(const thing_t* thing)
{
    if (!thing) {
        CHATBOX_ERROR("thing_unregister""Invalid thing");
        return;
    }

    for (int i = 0; i < registered_thing_count; i++) {
        if (registered_things[i] == thing) {
            for (int j = i; j < registered_thing_count - 1; j++) {
                registered_things[j] = registered_things[j + 1];
            }
            registered_thing_count--;
            thing_t **registered_things_new = (thing_t**)realloc(registered_things, registered_thing_count * sizeof(thing_t*));
            if (registered_things_new == NULL) {
                CHATBOX_ERROR("thing_unregister""realloc failed.");
                free(registered_things);
            }
            registered_things = registered_things_new;

            return;
        }
    }

    CHATBOX_ERROR("thing_unregister""Thing not found");
}

const char* thing_get_descript(void)
{
    cJSON* root = cJSON_CreateArray();
    if (!root) {
        CHATBOX_ERROR("thing_get_descript""Failed to create JSON root");
        return NULL;
    }

    for (int i = 0; i < registered_thing_count; i++) {
        if (!registered_things || !registered_things[i]) {
            CHATBOX_ERROR("thing_get_descript""Invalid thing at index %d", i);
            continue;
        }

        const thing_t* thing = registered_things[i];
        cJSON* thing_json = cJSON_CreateObject();
        if (!thing_json) {
            CHATBOX_ERROR("thing_get_descript""Failed to create thing JSON object");
            continue;
        }

        cJSON_AddStringToObject(thing_json, "name", thing->name);

        cJSON* methods_json = cJSON_CreateArray();
        if (!methods_json) {
            CHATBOX_ERROR("thing_get_descript""Failed to create methods JSON array");
            cJSON_Delete(thing_json);
            continue;
        }

        for (int j = 0; j < thing->method_count; j++) {
            if (!thing->methods || !thing->methods[j].name) {
                CHATBOX_ERROR("thing_get_descript""Invalid method at index %d for thing %s", j, thing->name);
                continue;
            }
            const method_t* method = &thing->methods[j];
            if (!method || !method->name) {
                CHATBOX_ERROR("thing_get_descript""Invalid method at index %d", j);
                continue;
            }
            cJSON* method_json = cJSON_CreateObject();
            if (!method_json) {
                CHATBOX_ERROR("thing_get_descript""Failed to create method JSON object");
                continue;
            }

            cJSON_AddStringToObject(method_json, "name", method->name);

            cJSON* params_json = cJSON_CreateArray();
            if (!params_json) {
                CHATBOX_ERROR("thing_get_descript""Failed to create parameters JSON array");
                cJSON_Delete(method_json);
                continue;
            }

            for (int k = 0; k < method->param_count; k++) {
                if (!method->params || !method->params[k].name) {
                    CHATBOX_ERROR("thing_get_descript""Invalid parameter at index %d for method %s", k, method->name);
                    continue;
                }

                const method_param_t* param = &method->params[k];
                cJSON* param_json = cJSON_CreateObject();
                if (!param_json) {
                    CHATBOX_ERROR("thing_get_descript""Failed to create parameter JSON object");
                    continue;
                }

                cJSON_AddStringToObject(param_json, "name", param->name);
                cJSON_AddStringToObject(param_json, "type", param->type == VALUE_TYPE_NUMBER ? "number" :
                                                          param->type == VALUE_TYPE_STRING ? "string" : "boolean");
                cJSON_AddBoolToObject(param_json, "required", param->required);
                cJSON_AddItemToArray(params_json, param_json);
            }

            cJSON_AddItemToObject(method_json, "parameters", params_json);
            cJSON_AddItemToArray(methods_json, method_json);
        }

        cJSON_AddItemToObject(thing_json, "methods", methods_json);
        cJSON_AddItemToArray(root, thing_json);
    }

    char* json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    return json_str;
}

void thing_invoke(const cJSON* command)
{
    if (!command) {
        CHATBOX_ERROR("Invalid input: command is NULL");
        return;
    }

    const cJSON* thing_name = cJSON_GetObjectItem(command, "name");
    if (!thing_name || !cJSON_IsString(thing_name)) {
        CHATBOX_ERROR("Invalid command: missing or invalid 'thing' field");
        return;
    }

    thing_t* thing = NULL;
    for (int i = 0; i < registered_thing_count; i++) {
        if (strcmp(registered_things[i]->name, thing_name->valuestring) == 0) {
            thing = registered_things[i];
            break;
        }
    }

    if (!thing) {
       CHATBOX_ERROR("Thing not found: %s", thing_name->valuestring);
        return;
    }

    const cJSON* method_name = cJSON_GetObjectItem(command, "method");
    if (!method_name || !cJSON_IsString(method_name)) {
        CHATBOX_ERROR("Invalid command: missing or invalid 'method' field");
        return;
    }

    method_t* method = NULL;
    for (int i = 0; i < thing->method_count; i++) {
        if (strcmp(thing->methods[i].name, method_name->valuestring) == 0) {
            method = &thing->methods[i];
            break;
        }
    }

    if (!method) {
        CHATBOX_ERROR("Method not found: %s", method_name->valuestring);
        return;
    }

    const cJSON* input_params = cJSON_GetObjectItem(command, "parameters");
    if (!input_params || !cJSON_IsObject(input_params)) {
        CHATBOX_ERROR("Invalid command: missing or invalid 'parameters' field");
        return;
    }

    for (int i = 0; i < method->param_count; i++) {
        method_param_t* param = &method->params[i];
        const cJSON* input_param = cJSON_GetObjectItem(input_params, param->name);

        if (param->required && !input_param) {
            CHATBOX_ERROR("Parameter %s is required", param->name);
            return;
        }

        if (input_param) {
            switch (param->type) {
                case VALUE_TYPE_NUMBER:
                    if (!cJSON_IsNumber(input_param)) {
                        CHATBOX_ERROR("Invalid type for parameter %s: expected number", param->name);
                        return;
                    }
                    param->value.number = input_param->valueint;
                    break;
                case VALUE_TYPE_STRING:
                    if (!cJSON_IsString(input_param)) {
                        CHATBOX_ERROR("Invalid type for parameter %s: expected string", param->name);
                        return;
                    }
                    param->value.string = input_param->valuestring;
                    break;
                case VALUE_TYPE_BOOLEAN:
                    if (!cJSON_IsBool(input_param)) {
                        CHATBOX_ERROR("Invalid type for parameter %s: expected boolean", param->name);
                        return;
                    }
                    param->value.boolean = cJSON_IsTrue(input_param);
                    break;
                default:
                    CHATBOX_ERROR("Unknown parameter type for %s", param->name);
                    return;
            }
        }
    }

    method->invoke();
}
