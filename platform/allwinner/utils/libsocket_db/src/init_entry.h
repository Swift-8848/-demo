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
#ifndef __INIT_ENTRY_H
#define __INIT_ENTRY_H

#include "xml_packet.h"

#define PASS 1
#define FAILED 0

#define HEAD_SIZE 20
#define MAGIC 0x54545450
#define VERSION 0x00000001

//head file for init_entry.c
int init_entry();
int waitSocketConnect();
int sendStartCase(const char *testname);
int sendResult(const char *testname, const char *mark, int result);
int sendTip(const char *testname, const char *tip);
int sendTestEnd(int result, const char *mark);
int sendCMDselect(const char *testname, const char *tip, const char* mark, int timeout);
int sendCMDOperator(const char *testname, const char *plugin, const char * datatype, char * data);
int sendEdit(const char *testname, const char *tip, const char *editvalue, const char *mark, int timeout);
int downloadFileRequest(struct fileInfo *file, const char *testname, const char *mark);
int uploadFileRequest(struct fileInfo *file, const char *testname, const char *mark);
int sendShowResRequest(struct fileInfo *file, const char *type, const char *testname, const char *mark);
int sendStartTestResponse(struct devInfo *dev, int result, const char *mark, int msgid);
int sendCommonResponse(int result, const char *mark, int msgid);
int getReturn(int  msgid);
int getValue(int msgid, const char* szKey, char*szValue, int *nLen);
int getPacketType(int msgid, char *type);
int msgidInit();
int msgidExit();
int getMsgid();
int sendStartRes2pc(int id);
char *add_head(char* buf, int payloadsize,int externsize,int type);

/* fix bug for testcase */
int sendStartCase_fix(const char *testname, char *buf);
int sendResult_fix(const char *testname, const char *mark, int result, char *buf);
int sendTip_fix(const char *testname, const char *tip, char *buf);
int sendTestEnd_fix(int result, const char *mark, char *buf);
int sendCMDselect_fix(const char *testname, const char *tip, const char* mark, int timeout, char *buf);
int sendCMDOperator_fix(const char *testname, const char *plugin, const char * datatype, char * data, char *buf);
int sendEdit_fix(const char *testname, const char *tip, const char *editvalue, const char *mark, int timeout, char *buf);
int downloadFileRequest_fix(struct fileInfo *file, const char* testname, const char *mark, char *buf);
int uploadFileRequest_fix(struct fileInfo *file, const char *testname, const char *mark, char *buf);
int sendShowResRequest_fix(struct fileInfo *file, const char *type, const char *testname, const char *mark, char *buf);
int sendStartTestResponse_fix(struct devInfo *dev, int result, const char *mark, int msgid, char *buf);
int sendCommonResponse_fix(int result, const char *mark, int msgid, char *buf);
int getPacketType_fix(char *buf, char *type);
int getValue_fix(char *buf, const char* szKey, char*szValue, int *nLen);
int getReturn_fix(char *buf);
int getPacketBuff_fix(char *buf, char *xmlBuffer, char *extBuffer, int *xmlLen, int *extLen);

#endif
