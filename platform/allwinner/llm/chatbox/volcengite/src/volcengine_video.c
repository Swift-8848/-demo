#include "volcengine_video.h"

static Volcengine_VideoContext *_pContext = NULL;
static volcengine_ipc_stream_cb video_stream_cb = NULL;

static Volcengine_VideoContext *get_volcengine_videocontext() { return _pContext; }

static ERRORTYPE Volcengine_VencCallbackWrapper(void *cookie, MPP_CHN_S *pChn, MPP_EVENT_TYPE event,
                                                void *pEventData)
{
    Volcengine_VideoContext *pContext = (Volcengine_VideoContext *)cookie;
    ERRORTYPE ret = 0;

    if (MOD_ID_VENC == pChn->mModId) {
        VENC_CHN mVEncChn = pChn->mChnId;
        switch (event) {
        case MPP_EVENT_LINKAGE_ISP2VE_PARAM_EXTRA: {
            VENC_Isp2VeExtraParam *pExtraParam = (VENC_Isp2VeExtraParam *)pEventData;
            pExtraParam->eEnCameraMove = CAMERA_ADAPTIVE_STATIC;
            break;
        }
        default: {
            break;
        }
        }
    }

    return SUCCESS;
}

static void configViAttr(Volcengine_VideoContext *pContext)
{
    memset(&pContext->mViAttr, 0, sizeof(VI_ATTR_S));
    pContext->mViAttr.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    pContext->mViAttr.memtype = V4L2_MEMORY_MMAP;
    pContext->mViAttr.format.pixelformat =
        (__u32)map_PIXEL_FORMAT_E_to_V4L2_PIX_FMT(MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420);
    pContext->mViAttr.format.field = V4L2_FIELD_NONE;
    pContext->mViAttr.format.colorspace = V4L2_COLORSPACE_REC709;
    pContext->mViAttr.format.width = SENSOR_WIDTH;
    pContext->mViAttr.format.height = SENSOR_HEIGHT;
    pContext->mViAttr.nbufs = 5;
    pContext->mViAttr.nplanes = 2;
    pContext->mViAttr.wdr_mode = 0;
    pContext->mViAttr.fps = 20;
    pContext->mViAttr.drop_frame_num = 0;
}

static void configVencAttr(Volcengine_VideoContext *pContext)
{
    memset(&pContext->mVencChnAttr, 0, sizeof(VENC_CHN_ATTR_S));

    pContext->mVencChnAttr.VeAttr.mVippID = pContext->mViDev;
    pContext->mVencChnAttr.VeAttr.Type = PT_H264;
    pContext->mVencChnAttr.VeAttr.MaxKeyInterval = 100;
    pContext->mVencChnAttr.VeAttr.SrcPicWidth = SENSOR_WIDTH;
    pContext->mVencChnAttr.VeAttr.SrcPicHeight = SENSOR_HEIGHT;
    pContext->mVencChnAttr.VeAttr.Field = VIDEO_FIELD_FRAME;
    pContext->mVencChnAttr.VeAttr.PixelFormat = MM_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    pContext->mVencChnAttr.VeAttr.mColorSpace = V4L2_COLORSPACE_REC709;
    pContext->mVencChnAttr.VeAttr.mDropFrameNum = 0;
    pContext->mVencChnAttr.VeAttr.mVeRefFrameLbcMode = VENC_REF_FRAME_LBC_MODE_2_5X;
    pContext->mVencChnAttr.VeAttr.mVeRecRefBufReduceEnable = 0;
    pContext->mVencChnAttr.VeAttr.mVbrOptEnable = 1;
    pContext->mVencChnAttr.EncppAttr.eEncppSharpSetting = VencEncppSharp_FollowISPConfig;
    pContext->mVencChnAttr.VeAttr.Rotate = ROTATE_NONE;
    pContext->mVencChnAttr.RcAttr.mProductMode = 0;

    pContext->mVencChnAttr.VeAttr.AttrH264e.BufSize = 0;
    pContext->mVencChnAttr.VeAttr.AttrH264e.mThreshSize = 0;
    pContext->mVencChnAttr.VeAttr.AttrH264e.bByFrame = TRUE;
    pContext->mVencChnAttr.VeAttr.AttrH264e.Profile = (unsigned int)H264_PROFILE_BASE;
    pContext->mVencChnAttr.VeAttr.AttrH264e.mLevel = VENC_H264LevelDefault;
    pContext->mVencChnAttr.VeAttr.AttrH264e.PicWidth = SENSOR_WIDTH;
    pContext->mVencChnAttr.VeAttr.AttrH264e.PicHeight = SENSOR_HEIGHT;
    pContext->mVencChnAttr.VeAttr.AttrH264e.mbPIntraEnable = TRUE;

    pContext->mVencChnAttr.RcAttr.mRcMode = VENC_RC_MODE_H264VBR;
    pContext->mVencChnAttr.RcAttr.mAttrH264Vbr.mMaxBitRate = 1048576;  // 1.5Mbps
    pContext->mVencChnAttr.RcAttr.mAttrH264Vbr.mSrcFrmRate = 20;
    pContext->mVencChnAttr.RcAttr.mAttrH264Vbr.mDstFrmRate = 15;

    pContext->mVencChnAttr.GopAttr.enGopMode = VENC_GOPMODE_NORMALP;
    pContext->mVencChnAttr.GopAttr.mGopSize = 2;
}

static void configVencRc(Volcengine_VideoContext *pContext)
{
    pContext->mVencRcParam.EnIFrmMbRcMoveStatusEnable = 0;
    pContext->mVencRcParam.EnIFrmMbRcMoveStatus = 3;
    pContext->mVencRcParam.mBitsRatioEnable = 0;

    pContext->mVencRcParam.mBitsRatio.nSceneCoef[0] = 20;
    pContext->mVencRcParam.mBitsRatio.nSceneCoef[1] = 17;
    pContext->mVencRcParam.mBitsRatio.nSceneCoef[2] = 15;
    pContext->mVencRcParam.mBitsRatio.nMoveCoef[0] = 1;
    pContext->mVencRcParam.mBitsRatio.nMoveCoef[1] = 0.75;
    pContext->mVencRcParam.mBitsRatio.nMoveCoef[2] = 0.5;
    pContext->mVencRcParam.mBitsRatio.nMoveCoef[3] = 0.25;
    pContext->mVencRcParam.mBitsRatio.nMoveCoef[4] = 0.25;

    pContext->mVencRcParam.ParamH264Vbr.mMinQp = 25;
    pContext->mVencRcParam.ParamH264Vbr.mMaxQp = 45;
    pContext->mVencRcParam.ParamH264Vbr.mMaxPqp = 25;
    pContext->mVencRcParam.ParamH264Vbr.mMinPqp = 45;
    pContext->mVencRcParam.ParamH264Vbr.mQpInit = 37;
    pContext->mVencRcParam.ParamH264Vbr.mbEnMbQpLimit = 1;
    pContext->mVencRcParam.ParamH264Vbr.mMovingTh = 20;
    pContext->mVencRcParam.ParamH264Vbr.mQuality = 1;
    pContext->mVencRcParam.ParamH264Vbr.mIFrmBitsCoef = 10;
    pContext->mVencRcParam.ParamH264Vbr.mPFrmBitsCoef = 10;

    pContext->mVencRcParam.mBitsClipParam.dis_default_para = 0;
    pContext->mVencRcParam.mBitsClipParam.mode = 1;
    pContext->mVencRcParam.mBitsClipParam.en_gop_clip = 0;
    pContext->mVencRcParam.mBitsClipParam.gop_bit_ratio_th[0] = 0.58;
    pContext->mVencRcParam.mBitsClipParam.gop_bit_ratio_th[1] = 0.64;
    pContext->mVencRcParam.mBitsClipParam.gop_bit_ratio_th[2] = 1.25;

    const float coef_th[5][2] = {{-0.5, 0.2}, {-0.3, 0.3}, {-0.3, 0.3}, {-0.5, 0.5}, {0.4, 0.7}};
    memcpy(pContext->mVencRcParam.mBitsClipParam.coef_th, coef_th, sizeof(coef_th));
}

static void config2DFilter(Volcengine_VideoContext *pContext)
{
    memset(&pContext->m2DnrPara, 0, sizeof(s2DfilterParam));
    pContext->m2DnrPara.enable_2d_filter = 1;
    pContext->m2DnrPara.filter_strength_y = 127;
    pContext->m2DnrPara.filter_strength_uv = 127;
    pContext->m2DnrPara.filter_th_y = 11;
    pContext->m2DnrPara.filter_th_uv = 7;
}

static void config3Dnr(Volcengine_VideoContext *pContext)
{
    memset(&pContext->m3DnrPara, 0, sizeof(Venc3dFilterParam));
    pContext->m3DnrPara.e3dEn = 1;
}

static void configH264Vui(Volcengine_VideoContext *pContext)
{
    memset(&pContext->H264Vui, 0, sizeof(VENC_PARAM_H264_VUI_S));
    pContext->H264Vui.VuiBitstreamRestric.bitstream_restriction_flag = 1;
}

static void configVe2IspD2DLimit(Volcengine_VideoContext *pContext)
{
    memset(&pContext->mVe2IspD2DLimit, 0, sizeof(VencVe2IspD2DLimit));
    pContext->mVe2IspD2DLimit.en_d2d_limit = 0;
    pContext->mVe2IspD2DLimit.d2d_level[0] = 768;
    pContext->mVe2IspD2DLimit.d2d_level[1] = 640;
    pContext->mVe2IspD2DLimit.d2d_level[2] = 512;
    pContext->mVe2IspD2DLimit.d2d_level[3] = 448;
    pContext->mVe2IspD2DLimit.d2d_level[4] = 384;
    pContext->mVe2IspD2DLimit.d2d_level[5] = 320;
}

static void configVencForceConfWin(Volcengine_VideoContext *pContext)
{
#if 1
    int dstWidthAlign = AWALIGN(SENSOR_WIDTH, 16);
    int dstHeightAlign = AWALIGN(SENSOR_HEIGHT, 16);
    if (dstWidthAlign != SENSOR_WIDTH || dstHeightAlign != SENSOR_HEIGHT) {
        memset(&pContext->stConfWin, 0, sizeof(VencForceConfWin));
        pContext->stConfWin.en_force_conf = 1;
        pContext->stConfWin.left_offset = 0;
        pContext->stConfWin.right_offset = dstWidthAlign - SENSOR_WIDTH;
        pContext->stConfWin.top_offset = 0;
        pContext->stConfWin.bottom_offset = dstHeightAlign - SENSOR_HEIGHT;
    }
#endif
}

static void configVelinkAttr(Volcengine_VideoContext *pContext)
{
    memset(&pContext->stIspVeLinkAttr, 0, sizeof(VENC_IspVeLinkAttr));
    pContext->stIspVeLinkAttr.bEnableIsp2Ve = TRUE;
    pContext->stIspVeLinkAttr.bEnableVe2Isp = FALSE;
    pContext->stIspVeLinkAttr.nVipp = pContext->mViDev;
}

#if (ENABLE_LOCAL_PREVIEW == 1)
static ERRORTYPE createVoUIChannel(Volcengine_VideoContext *pContext)
{
    RTCL_LOGD("init\n");
    pContext->nVoDev = 0;
    AW_MPI_VO_Enable(pContext->nVoDev);
    pContext->nUILayer = 4;
    AW_MPI_VO_AddOutsideVideoLayer(pContext->nUILayer);
    AW_MPI_VO_CloseVideoLayer(pContext->nUILayer);

    int hlay0 = 0;
    while (hlay0 < VO_MAX_LAYER_NUM) {
        if (SUCCESS == AW_MPI_VO_EnableVideoLayer(hlay0)) {
            break;
        }
        hlay0 += 4;
    }
    if (hlay0 >= VO_MAX_LAYER_NUM) {
        RTCL_LOGE("error: enable video layer failed\n");
    }

    VO_PUB_ATTR_S stPubAttr;
    memset(&stPubAttr, 0, sizeof(VO_PUB_ATTR_S));
    AW_MPI_VO_GetPubAttr(pContext->nVoDev, &stPubAttr);
    stPubAttr.enIntfType = VO_INTF_LCD;
    stPubAttr.enIntfSync = VO_OUTPUT_NTSC;
    AW_MPI_VO_SetPubAttr(pContext->nVoDev, &stPubAttr);

    pContext->nVoLayer = hlay0;
    AW_MPI_VO_GetVideoLayerAttr(pContext->nVoLayer, &pContext->stLayerAttr);
    pContext->stLayerAttr.stDispRect.X = 0;
    pContext->stLayerAttr.stDispRect.Y = 0;
    pContext->stLayerAttr.stDispRect.Width = JPEG_WIDTH;
    pContext->stLayerAttr.stDispRect.Height = JPEG_HEIGHT;
    AW_MPI_VO_SetVideoLayerAttr(pContext->nVoLayer, &pContext->stLayerAttr);

    ERRORTYPE eRet = AW_MPI_VO_CreateChn(pContext->nVoLayer, pContext->nVOChn);
    if (eRet != SUCCESS) {
        RTCL_LOGE("fatal error: create vo channel[%d-%d] failed\n", pContext->nVoLayer,
                  pContext->nVOChn);
    }
    MPPCallbackInfo cbInfo;
    cbInfo.cookie = (void *)pContext;
    cbInfo.callback = (MPPCallbackFuncType)&Volcengine_VencCallbackWrapper;
    AW_MPI_VO_RegisterCallback(pContext->nVoLayer, pContext->nVOChn, &cbInfo);
    AW_MPI_VO_SetChnDispBufNum(pContext->nVoLayer, pContext->nVOChn, 2);
    RTCL_LOGD("create Vo channel[%d] success!\n", pContext->nVOChn);

    /* bind clock,vo, viChn
    (because frame information has 'pts', there is no need to bind clock channel now)
    */
    MPP_CHN_S VOChn = {MOD_ID_VOU, pContext->nVoLayer, pContext->nVOChn};
    MPP_CHN_S VIChn = {MOD_ID_VIU, pContext->mViDev, pContext->mViChn_UI};
    AW_MPI_SYS_Bind(&VIChn, &VOChn);

    RTCL_LOGD("finsh\n");
}
#endif

static ERRORTYPE createViChannel(Volcengine_VideoContext *pContext)
{
    ERRORTYPE ret;

    pContext->mViDev = 0;
    pContext->mIspDev = 0;
    pContext->mViChn = 0;
#if (ENABLE_LOCAL_PREVIEW == 1)
    pContext->mViChn_UI = 1;
#endif

    ret = AW_MPI_VI_CreateVipp(pContext->mViDev);
    if (ret != SUCCESS) {
        RTCL_LOGE("Create VI device failed!\n");
        return ret;
    }

    ret = AW_MPI_VI_SetVippAttr(pContext->mViDev, &pContext->mViAttr);
    if (ret != SUCCESS) {
        RTCL_LOGE("Set VI attribute failed!\n");
        goto err_destroy_vipp;
    }

#if ISP_RUN
    ret = AW_MPI_ISP_Run(pContext->mIspDev);
    if (ret != SUCCESS) {
        RTCL_LOGE("ISP run failed!\n");
        return -1;
    }
#endif

    ViVirChnAttrS stVirChnAttr;
    memset(&stVirChnAttr, 0, sizeof(ViVirChnAttrS));
    stVirChnAttr.mbRecvInIdleState = TRUE;
    ret = AW_MPI_VI_CreateVirChn(pContext->mViDev, pContext->mViChn, &stVirChnAttr);
    if (ret != SUCCESS) {
        RTCL_LOGE("Create VI channel failed!\n");
        goto err_destroy_vipp;
    }

#if (ENABLE_LOCAL_PREVIEW == 1)
    ret = AW_MPI_VI_CreateVirChn(pContext->mViDev, pContext->mViChn_UI, NULL);
    if (ret != SUCCESS) {
        RTCL_LOGE("Create VI channel UI failed!\n");
        goto err_destroy_virchn;
    }
#endif

    ret = AW_MPI_VI_EnableVipp(pContext->mViDev);
    if (ret != SUCCESS) {
        RTCL_LOGE("Enable VI device failed!\n");
#if (ENABLE_LOCAL_PREVIEW == 1)
        goto err_destroy_virchn_ui;
#else
        goto err_destroy_virchn;
#endif
    }

    return SUCCESS;

#if (ENABLE_LOCAL_PREVIEW == 1)
err_destroy_virchn_ui:
    AW_MPI_VI_DestroyVirChn(pContext->mViDev, pContext->mViChn_UI);
#endif
err_destroy_virchn:
    AW_MPI_VI_DestroyVirChn(pContext->mViDev, pContext->mViChn);
err_destroy_vipp:
    AW_MPI_VI_DestroyVipp(pContext->mViDev);
    return ret;
}

static ERRORTYPE createVencChannel(Volcengine_VideoContext *pContext)
{
    ERRORTYPE ret;

    pContext->mVeChn = 0;
    while (pContext->mVeChn < VENC_MAX_CHN_NUM) {
        ret = AW_MPI_VENC_CreateChn(pContext->mVeChn, &pContext->mVencChnAttr);
        if (SUCCESS == ret) {
            RTCL_LOGD("create venc channel[%d] success!\n", pContext->mVeChn);
            break;
        } else if (ERR_VENC_EXIST == ret) {
            RTCL_LOGD("venc channel[%d] exist, find next!\n", pContext->mVeChn);
            pContext->mVeChn++;
        } else {
            RTCL_LOGD("create venc channel[%d] ret[0x%x], find next!\n", pContext->mVeChn, ret);
            pContext->mVeChn++;
        }
    }

    if (pContext->mVeChn >= VENC_MAX_CHN_NUM) {
        pContext->mVeChn = MM_INVALID_CHN;
        RTCL_LOGE("Create VENC channel failed!\n");
        return FAILURE;
    }

    AW_MPI_VENC_SetRcParam(pContext->mVeChn, &pContext->mVencRcParam);
    AW_MPI_VENC_Set2DFilter(pContext->mVeChn, &pContext->m2DnrPara);
    AW_MPI_VENC_Set3DFilter(pContext->mVeChn, &pContext->m3DnrPara);
    AW_MPI_VENC_SetH264Vui(pContext->mVeChn, &pContext->H264Vui);
    AW_MPI_VENC_SetH264NalRefIdcNoneZeroValue(pContext->mVeChn, 3);
    AW_MPI_VENC_SetVe2IspD2DLimit(pContext->mVeChn, &pContext->mVe2IspD2DLimit);

    if (pContext->stConfWin.en_force_conf == 1) {
        AW_MPI_VENC_SetForceConfWin(pContext->mVeChn, &pContext->stConfWin);
    }

    VencVbrOptParam stVbrOptParam;
    memset(&stVbrOptParam, 0, sizeof(VencVbrOptParam));
    AW_MPI_VENC_GetVbrOptParam(pContext->mVeChn, &stVbrOptParam);
    stVbrOptParam.sRcPriority = VENC_RC_RT_BIT_RATE_FIRST;
    stVbrOptParam.eQualityLevel = VENC_QUALITY_LOW_LEVEL;
    AW_MPI_VENC_SetVbrOptParam(pContext->mVeChn, &stVbrOptParam);

    MPPCallbackInfo cbInfo = {pContext, (MPPCallbackFuncType)&Volcengine_VencCallbackWrapper};
    AW_MPI_VENC_RegisterCallback(pContext->mVeChn, &cbInfo);

    AW_MPI_VENC_EnableIspVeLink(pContext->mVeChn, &pContext->stIspVeLinkAttr);

    return SUCCESS;
}

static ERRORTYPE bindViToVenc(Volcengine_VideoContext *pContext)
{
    MPP_CHN_S ViChn = {MOD_ID_VIU, pContext->mViDev, pContext->mViChn};
    MPP_CHN_S VeChn = {MOD_ID_VENC, 0, pContext->mVeChn};
    ERRORTYPE ret = AW_MPI_SYS_Bind(&ViChn, &VeChn);
    if (ret != SUCCESS) {
        RTCL_LOGE("Bind VI to VENC failed!\n");
        return ret;
    }
    return SUCCESS;
}

static void destroyViChannel(Volcengine_VideoContext *pContext)
{
    if (pContext->mViChn != MM_INVALID_CHN) {
        RTCL_LOGD("Disabling and destroying VI channel...\n");

        AW_MPI_VI_DestroyVirChn(pContext->mViDev, pContext->mViChn);
        AW_MPI_VI_DisableVipp(pContext->mViDev);
#if ISP_RUN
        AW_MPI_ISP_Stop(pContext->mIspDev);
#endif
        AW_MPI_VI_DestroyVipp(pContext->mViDev);
        pContext->mViChn = MM_INVALID_CHN;
    }
}

static void destroyVencChannel(Volcengine_VideoContext *pContext)
{
    if (pContext->mVeChn != MM_INVALID_CHN) {
        RTCL_LOGD("Destroying VENC channel...\n");
        AW_MPI_VENC_DestroyChn(pContext->mVeChn);
        pContext->mVeChn = MM_INVALID_CHN;
    }
}

static void *volcengine_video_stream_cb(void *data)
{
    RTCL_LOGD("Video stream callback thread started\n");

    ERRORTYPE ret;
    Volcengine_VideoContext *pContext = (Volcengine_VideoContext *)data;
    VENC_STREAM_S stream;
    VENC_PACK_S pack;
    stream.mPackCount = 1;
    stream.mpPack = &pack;

#ifdef ENABLE_VIDEO_DUMP
    FILE *mOutputFileFp = fopen(MOUNT_PATH "h264.raw", "wb");
    if (!mOutputFileFp) {
        RTCL_LOGE("Failed to open output file!\n");
        return NULL;
    }
#endif

    // 获取SPS/PPS头信息
    VencHeaderData SpsPpsInfo;
    AW_MPI_VENC_GetH264SpsPpsInfo(pContext->mVeChn, &SpsPpsInfo);

    while (!pContext->mOverFlag) {
        if (AW_MPI_VENC_GetStream(pContext->mVeChn, &stream, 1000) == SUCCESS) {
            if (video_stream_cb) {
                size_t total_len = (stream.mpPack ? stream.mpPack->mLen0 : 0) +
                                   (stream.mpPack ? stream.mpPack->mLen1 : 0);

                int is_key_frame = 0;
                if (stream.mpPack) {
                    if (stream.mpPack->mDataType.enH264EType == H264E_NALU_IPSLICE ||
                        stream.mpPack->mDataType.enH264EType == H264E_NALU_ISLICE) {
                        is_key_frame = 1;
                    }
                }

                if (is_key_frame) {
                    total_len += SpsPpsInfo.nLength;
                }

                unsigned char *combined_buf = (unsigned char *)malloc(total_len);
                if (!combined_buf) {
                    RTCL_LOGE("Failed to allocate memory for combined buffer!\n");
                    ret = AW_MPI_VENC_ReleaseStream(pContext->mVeChn, &stream);
                    if (ret < 0) {
                        RTCL_LOGE("Failed to release stream!\n");
                    }
                    continue;
                }

                size_t offset = 0;

                if (is_key_frame) {
                    memcpy(combined_buf + offset, SpsPpsInfo.pBuffer, SpsPpsInfo.nLength);
                    offset += SpsPpsInfo.nLength;
                }

                if (stream.mpPack && stream.mpPack->mLen0) {
                    memcpy(combined_buf + offset, stream.mpPack->mpAddr0, stream.mpPack->mLen0);
                    offset += stream.mpPack->mLen0;
                }

                if (stream.mpPack && stream.mpPack->mLen1) {
                    memcpy(combined_buf + offset, stream.mpPack->mpAddr1, stream.mpPack->mLen1);
                }

                ret = video_stream_cb(combined_buf, total_len);

#ifdef ENABLE_VIDEO_DUMP
                if (mOutputFileFp) {
                    fwrite(combined_buf, 1, total_len, mOutputFileFp);
                }
#endif

                free(combined_buf);
            }
            ret = AW_MPI_VENC_ReleaseStream(pContext->mVeChn, &stream);
            if (ret < 0) {
                RTCL_LOGE("Failed to release stream!\n");
            }
        } else {
            RTCL_LOGE("VeChn[%d] get stream failed! ret=0x%x\n", pContext->mVeChn, ret);
            continue;
        }
    }

#ifdef ENABLE_VIDEO_DUMP
    if (mOutputFileFp) {
        fclose(mOutputFileFp);
    }
#endif

    RTCL_LOGD("Video stream callback thread exited\n");
    return NULL;
}

void volcengine_video_register_stream_cb(volcengine_ipc_stream_cb cb)
{
    RTCL_LOGD("Registering video stream callback\n");
    video_stream_cb = cb;
}

int volcengine_video_init(Volcengine_VideoContext *pContext)
{
    RTCL_LOGD("Initializing video module...\n");

    ERRORTYPE ret;

    _pContext = pContext;

#if 0
    // audio already
    // Initialize system configuration
    pContext->mSysConf.nAlignWidth = 32;
    AW_MPI_SYS_SetConf(&pContext->mSysConf);
    ret = AW_MPI_SYS_Init();
    if (ret != SUCCESS) {
        RTCL_LOGE("System initialization failed!\n");
        return -1;
    }
#endif

    configViAttr(pContext);

    // Create video channels
    ret = createViChannel(pContext);
    if (ret != SUCCESS) {
        RTCL_LOGE("Create VI channel failed!\n");
        return -1;
    }

#if (ENABLE_LOCAL_PREVIEW == 1)
    createVoUIChannel(pContext);
#endif

    configVencAttr(pContext);
    configVencRc(pContext);
    config2DFilter(pContext);
    config3Dnr(pContext);
    configH264Vui(pContext);
    configVe2IspD2DLimit(pContext);
    configVencForceConfWin(pContext);
    configVelinkAttr(pContext);

    ret = createVencChannel(pContext);
    if (ret != SUCCESS) {
        RTCL_LOGE("Create VENC channel failed!\n");
        destroyViChannel(pContext);

        return -1;
    }

    // Bind video channels
    ret = bindViToVenc(pContext);
    if (ret != SUCCESS) {
        RTCL_LOGE("Bind VI to VENC failed!\n");
        destroyVencChannel(pContext);
        destroyViChannel(pContext);

        return -1;
    }

    RTCL_LOGD("Video module initialization completed successfully\n");
    return 0;
}

int volcengine_video_start(Volcengine_VideoContext *pContext)
{
    RTCL_LOGD("Starting video module...\n");

    ERRORTYPE ret;

    pContext->mOverFlag = FALSE;
    ret = pthread_create(&pContext->mThdId, NULL, volcengine_video_stream_cb, pContext);
    if (ret != 0) {
        RTCL_LOGE("Create video stream thread failed!\n");
        return -1;
    }

    // VENC_IspVeLinkAttr stIspVeLinkAttr;
    // memset(&stIspVeLinkAttr, 0, sizeof(VENC_IspVeLinkAttr));
    // stIspVeLinkAttr.bEnableIsp2Ve = TRUE;
    // stIspVeLinkAttr.bEnableVe2Isp = FALSE;
    // stIspVeLinkAttr.nVipp = pContext->mViDev;

    // ret = AW_MPI_VENC_EnableIspVeLink(pContext->mVeChn, &stIspVeLinkAttr);
    // if (ret != SUCCESS) {
    //     RTCL_LOGE("Enable ISP-VENC link failed!\n");
    //     AW_MPI_VI_DisableVipp(pContext->mViDev);
    //     return -1;
    // }

    ret = AW_MPI_VI_EnableVirChn(pContext->mViDev, pContext->mViChn);
    if (ret != SUCCESS) {
        RTCL_LOGE("Enable VI channel failed!\n");
        AW_MPI_VI_DisableVipp(pContext->mViDev);
        return -1;
    }

    ret = AW_MPI_VENC_StartRecvPic(pContext->mVeChn);
    if (ret != SUCCESS) {
        RTCL_LOGE("Start VENC receive picture failed!\n");
        AW_MPI_VI_DisableVirChn(pContext->mViDev, pContext->mViChn);
        AW_MPI_VI_DisableVipp(pContext->mViDev);
        return -1;
    }
#if (ENABLE_LOCAL_PREVIEW == 1)
    RTCL_LOGD("enable ui vo start\n");
    ret = AW_MPI_VI_EnableVirChn(pContext->mViDev, pContext->mViChn_UI);
    if (ret != SUCCESS) {
        RTCL_LOGE("fatal error! enableVirChn ui fail!\n");
    }
    AW_MPI_VO_StartChn(pContext->nVoLayer, pContext->nVOChn);
    RTCL_LOGD("start finish\n");
#if ISP_RUN
    AW_MPI_ISP_SwitchIspConfig(pContext->mIspDev, NORMAL_CFG);
#endif
#endif

    RTCL_LOGD("Video module started successfully\n");
    return 0;
}

int volcengine_video_stop(Volcengine_VideoContext *pContext)
{
    RTCL_LOGD("Stopping video module...\n");

    if (!pContext) {
        RTCL_LOGE("Invalid context!\n");
        return -1;
    }

    pContext->mOverFlag = TRUE;
    usleep(100 * 1000);

    if (pContext->mThdId) {
        pthread_join(pContext->mThdId, NULL);
    }

    AW_MPI_VI_DisableVirChn(pContext->mViDev, pContext->mViChn);
    AW_MPI_VENC_StopRecvPic(pContext->mVeChn);

    RTCL_LOGD("Video module stopped successfully\n");
    return 0;
}

int volcengine_video_deinit(Volcengine_VideoContext *pContext)
{
    RTCL_LOGD("Deinitializing video module...\n");

    if (!pContext) {
        RTCL_LOGE("Invalid context!\n");
        return -1;
    }

    destroyVencChannel(pContext);
    destroyViChannel(pContext);
#if 0
    // audio already
    AW_MPI_SYS_Exit();
#endif

    _pContext = NULL;

    RTCL_LOGD("Video module deinitialized successfully\n");
    return 0;
}