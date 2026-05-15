#ifndef _VIDEOSOFTDEC_DATATYPE_H_
#define _VIDEOSOFTDEC_DATATYPE_H_

#include <libavcodec/avcodec.h>
#include <libavcodec/codec_id.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>

#include "VideoSoftDec_InputThread.h"
#include "mm_component.h"
#include "plat_defines.h"
#include "plat_errno.h"
#include "plat_math.h"
#include "plat_type.h"

#ifdef __cplusplus
extern "C" {
#endif                           /* End of #ifdef __cplusplus */
#define VDECSOFT_VO_FRAME_SUM 4  // min 3
#define MAX_CANUSE_VDECSOFT_FRAME_SUM VDECSOFT_VO_FRAME_SUM
/*vedclib will allocate three frames by default. When creating a buff to store decoded frames, it
 * will first apply for memory and then use the BUFF cached in the previous list. Normally, it needs
 * 3 more packets than the decoded frames. */
#define MAX_VDECSOFT_BUFFERPOLL_FRAME_SUM (VDECSOFT_VO_FRAME_SUM + 3)

#define MAX_VDECSOFTODER_IN_PORTS 2
#define MAX_VDECSOFTODER_PORTS (MAX_VDECSOFTODER_IN_PORTS + 1)

typedef enum VIDEOSOFTDECODER_PORT_SUFFIX_DEFINITION {
    VDECSOFT_PORT_SUFFIX_DEMUX = 0,
    VDECSOFT_PORT_SUFFIX_CLOCK = 1,
} VIDEOSOFTDECODER_PORT_SUFFIX_DEFINITION;

typedef struct {
    uint8_t *pBuffer;
    int nFilledLen;
} StreamData;

typedef struct {
    uint8_t *pCodecSpecificData;
    int nCodecSpecificDataLen;
} CodecSpecificInfo;

// 定义起始码类型
typedef enum {
    START_CODE_3_BYTE = 3,  // 0x00 0x00 0x01
    START_CODE_4_BYTE = 4   // 0x00 0x00 0x00 0x01
} StartCodeType;

// 定义NALU类型
typedef enum {
    NALU_TYPE_SPS = 7,
    NALU_TYPE_PPS = 8,
    NALU_TYPE_IDR = 5,
    NALU_TYPE_SEI = 6,
    NALU_TYPE_AUD = 9
} NaluType;

typedef struct {
    uint8_t *annexBHeader;
    int annexBHeaderLen;
    uint8_t naluLengthSize;
    StartCodeType startCodeType;

    // 缓冲区管理
    uint8_t *buffer;
    int bufferSize;
    BOOL bufferInitialized;
} AnnexBConverter;

typedef struct VdecSoftContext {
    const AVCodec *pCodec;
    AVCodecParserContext *parser;
    AVCodecContext *pCodecCtx;
    AVPacket *pPacket;
    int activeFrameIndex;
    int rendered_frames;
    int decoded_frames;
} VdecSoftContext;

typedef struct VIDEOSOFTDECDATATYPE {
    COMP_STATETYPE state;
    COMP_HANDLETYPE hSelf;
    COMP_CALLBACKTYPE *pCallbacks;
    void *pAppData;

    MPP_CHN_S mMppChnInfo;
    VDECSOFT_CHN_ATTR_S mChnAttr;
    VdecSoftContext vdec_ctx;

    int mVdecExtraFrameNum;

    struct list_head mIdleOutFrameList;
    struct list_head mReadyOutFrameList;
    struct list_head mUsedOutFrameList;

    int mFrameNodeNum;
    BOOL mWaitOutFrameFullFlag;
    BOOL mWaitOutFrameFlag;
    BOOL mWaitReadyFrameFlag;
    volatile BOOL mWaitVbsInputFlag;
    BOOL mWaitEmptyVbsFlag;

    pthread_mutex_t mStateLock;
    pthread_mutex_t mVbsInputMutex;
    pthread_mutex_t mOutFrameListMutex;
    pthread_mutex_t vdecCtxLock;
    pthread_cond_t mOutFrameFullCondition;
    pthread_cond_t mReadyFrameCondition;
    pthread_cond_t mEmptyVbsCondition;

    pthread_t thread_id;
    char mThreadName[32];
    message_queue_t cmd_queue;

    COMP_PORT_PARAM_TYPE sPortParam;
    COMP_PARAM_PORTDEFINITIONTYPE sInPortDef[MAX_VDECSOFTODER_IN_PORTS];
    COMP_PARAM_PORTEXTRADEFINITIONTYPE sInPortExtraDef[MAX_VDECSOFTODER_IN_PORTS];
    COMP_PARAM_PORTDEFINITIONTYPE sOutPortDef;
    COMP_INTERNAL_TUNNELINFOTYPE sInPortTunnelInfo[MAX_VDECSOFTODER_IN_PORTS];
    COMP_INTERNAL_TUNNELINFOTYPE sOutPortTunnelInfo;
    COMP_PARAM_BUFFERSUPPLIERTYPE sPortBufSupplier[MAX_VDECSOFTODER_PORTS];
    BOOL mInputPortTunnelFlag;
    BOOL mOutputPortTunnelFlag;
    VIDEOSOFTDEC_INPUT_DATA *pInputData;

    AnnexBConverter converter;  // spspps
    int priv_flag;
    BOOL mbEof;

} VIDEOSOFTDECDATATYPE;

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _VIDEOSOFTDEC_DATATYPE_H_ */
