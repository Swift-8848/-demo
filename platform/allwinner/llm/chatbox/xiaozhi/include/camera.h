#ifndef __CAMERA_H
#define __CAMERA_H

#ifdef __cplusplus
extern "C" {
#endif

#define DEFAULT_JPG_FILE "/mnt/UDISK/01.jpg"
#define JPG_FILE DEFAULT_JPG_FILE

extern struct McpTool camera_tool;

int camera_set_explain_url(char *url, char *token);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __CAMERA_H */