############################################################################################
# 			eyesee-mpp-middleware for tina(OpenWrt) Linux
#
#	eyesee-mpp is designed for CDR/SDV product, focus on video/audio capturing and encoding,
# it also can support video/audio decode.
#   eyesee-mpp-middleware provides basic libraries of mpp.
# libDisplay, etc.
#
# Version: v1.0
# Date   : 2019-1-23
# Author : PDC-PD5
############################################################################################
CUR_PATH := $(shell pwd)
CUR_INSTALLDEV_DIR := $(CUR_PATH)/InstallDev
CUR_INSTALL_DIR := $(CUR_PATH)/install

include $(CUR_PATH)/config/mpp_config.mk

CP:=cp -p

.PHONY: all clean Compile InstallDev install

all: Compile InstallDev install
	@echo ==================================================
	@echo build eyesee-mpp-middleware done!
	@echo ==================================================

Compile:
	@echo ==================================================
	@echo compile eyesee-mpp-middleware
	@echo ==================================================
	make -C media/LIBRARY/libPlugin/config                  -f tina.mk  all
	make -C media/LIBRARY/libIniParser                      -f tina.mk  all
	make -C media/LIBRARY/libdemuxer/libcore/base            -f tina.mk  all
	make -C media/LIBRARY/libPlugin/plugin                  -f tina.mk  all
ifneq ($(filter Y, $(MPPCFG_DEMUXER) $(MPPCFG_SAMPLE_CONFIGFILEPARSER)),)
#	make -C media/LIBRARY/libdemuxer/libcore/common          -f tina.mk  all
endif
	make -C media/utils -f tina.mk                                 all
ifeq ($(MPPCFG_MUXER),Y)
	make -C media/LIBRARY/libstream -f tina.mk                    all
	make -C media/LIBRARY/libFsWriter -f tina.mk                  all
	make -C media/LIBRARY/libmuxer/common/libavutil -f tina.mk    all
	make -C media/LIBRARY/libmuxer/mp3_muxer -f tina.mk           all
	make -C media/LIBRARY/libmuxer/aac_muxer -f tina.mk           all
	make -C media/LIBRARY/libmuxer/wav_muxer -f tina.mk           all
	make -C media/LIBRARY/libmuxer/mp4_muxer -f tina.mk           all
	make -C media/LIBRARY/libmuxer/mpeg2ts_muxer -f tina.mk       all
	make -C media/LIBRARY/libmuxer/raw_muxer -f tina.mk           all
	make -C media/LIBRARY/libmuxer/muxers -f tina.mk              all
endif
ifeq ($(MPPCFG_FILEREPAIR),Y)
	make -C media/LIBRARY/libfilerepair/ -f tina.mk           all
endif
ifeq ($(MPPCFG_ISE),Y)
	make -C media/LIBRARY/libISE -f tina.mk                       all
endif
ifeq ($(MPPCFG_DEMUXER),Y)
	make -C media/LIBRARY/libdemuxer/libcore/stream/file     -f tina.mk  all
ifeq ($(MPPCFG_STREAM_HTTP),Y)
	make -C media/LIBRARY/libdemuxer/libcore/stream/http     -f tina.mk  all
endif
ifeq ($(MPPCFG_STREAM_TCP),Y)
	make -C media/LIBRARY/libdemuxer/libcore/stream/tcp      -f tina.mk  all
endif
	make -C media/LIBRARY/libdemuxer/libcore/stream/base     -f tina.mk  all
ifeq ($(MPPCFG_PARSER_AAC),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/aac      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_ID3V2),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/id3v2    -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_MP3),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/mp3      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_MOV),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/mov      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_MPG),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/mpg      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_TS),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/ts       -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_WAV),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/wav      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_OGG),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/ogg      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_APE),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/ape      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_FLAC),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/flac      -f tina.mk  all
endif
ifeq ($(MPPCFG_PARSER_AMR),Y)
	make -C media/LIBRARY/libdemuxer/libcore/parser/amr      -f tina.mk  all
endif
	make -C media/LIBRARY/libdemuxer/libcore/parser/base     -f tina.mk  all
	make -C media/LIBRARY/libdemux -f tina.mk                     all
endif
ifneq ($(filter Y, $(MPPCFG_AENC) $(MPPCFG_ADEC)),)
	make -C media/LIBRARY/AudioLib/lib -f tina.mk       all
endif
ifeq ($(MPPCFG_AENC),Y)
	make -C media/LIBRARY/AudioLib/midware/encoding -f tina.mk all
endif
ifeq ($(MPPCFG_ADEC),Y)
	make -C media/LIBRARY/AudioLib/midware/decoding -f tina.mk all
endif
ifeq ($(MPPCFG_TEXTENC),Y)
	make -C media/LIBRARY/textEncLib -f tina.mk all
endif
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/audio_3a_libs -f tina.mk all
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/ans_nosc -f tina.mk all
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/agc_float_lib -f tina.mk all
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/drc_lib_debug -f tina.mk all
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/libAudioVpsDebug -f tina.mk all
# used to compile g726 decoder
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/g726 -f tina.mk       all
ifeq ($(MPPCFG_AEC),Y)
	make -C media/LIBRARY/aec_lib -f tina.mk all
endif
ifeq ($(MPPCFG_AGC),Y)
	make -C media/LIBRARY/agc_lib -f tina.mk all
endif
ifeq ($(MPPCFG_ANS),Y)
	make -C media/LIBRARY/ans_lib -f tina.mk all
endif
ifeq ($(MPPCFG_SOFTDRC),Y)
	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/drc_lib -f tina.mk all
endif
ifeq ($(MPPCFG_AIO),Y)
	make -C media/LIBRARY/libResample -f tina.mk all
	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/libAudioVps -f tina.mk all
endif
ifeq ($(MPPCFG_EIS),Y)
	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/libVideoStabilization -f tina.mk all
endif
ifeq ($(MPPCFG_VO),Y)
	make -C media/librender -f tina.mk                            all
endif
ifeq ($(MPPCFG_VI),Y)
	make -C media -f tina_mpp_vi.mk                     all
	make -C media -f tina_mpp_isp.mk                    all
endif
ifeq ($(MPPCFG_ISE),Y)
	make -C media -f tina_mpp_ise.mk                    all
endif
ifeq ($(MPPCFG_EIS),Y)
	make -C media -f tina_mpp_eis.mk                    all
endif
ifeq ($(MPPCFG_VO),Y)
	make -C media -f tina_mpp_vo.mk                     all
endif
ifeq ($(MPPCFG_UVC),Y)
	make -C media -f tina_mpp_uvc.mk                    all
endif

	make -C media/component -f tina.mk                            all
	make -C media -f tina.mk                                      all
#	make -C media/isp_tool                              all
	make -C media -f tina_mpp_static.mk                 all

#	make -C MallocMonitor -f tina.mk  all
ifeq ($(MPPCFG_SAMPLE_CONFIGFILEPARSER),Y)
	# must compile configfileparser before compile sample
	make -C sample/configfileparser -f tina.mk  all
endif

ifeq ($(MPPCFG_SAMPLE),Y)

ifeq ($(MPPCFG_SAMPLE_TAKE_PICTURE),Y)
	make -C sample -f tina.mk TARGET=sample_takePicture  all
endif
ifeq ($(MPPCFG_SAMPLE_MULTI_TAKE_PICTURE),Y)
	make -C sample -f tina.mk TARGET=sample_multi_takePicture  all
endif
ifeq ($(MPPCFG_SAMPLE_IDENTIFY_QRCODE),Y)
	make -C sample -f tina.mk TARGET=sample_identifyQRCode  all
endif
ifeq ($(MPPCFG_SAMPLE_VENC_GDCZOOM),Y)
	make -C sample -f tina.mk TARGET=sample_vencGdcZoom  all
endif
ifeq ($(MPPCFG_SAMPLE_VENC_RECREATE),Y)
	make -C sample -f tina.mk TARGET=sample_vencRecreate  all
endif

ifeq ($(MPPCFG_SAMPLE_ONLINEVENC),Y)
	make -C sample -f tina.mk TARGET=sample_OnlineVenc  all
endif
ifeq ($(MPPCFG_SAMPLE_VENC_QPMAP),Y)
	make -C sample -f tina.mk TARGET=sample_vencQpMap  all
endif
ifeq ($(MPPCFG_SAMPLE_ENCPPGDCOFFLINE),Y)
	make -C sample -f tina.mk TARGET=sample_EncppGdcOffline  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2VO_ZOOM),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2vo_zoom  all
endif
ifeq ($(MPPCFG_SAMPLE_CODEC_PARALLEL),Y)
	make -C sample -f tina.mk TARGET=sample_CodecParallel  all
endif

ifeq ($(MPPCFG_SAMPLE_ADEC),Y)
	make -C sample -f tina.mk TARGET=sample_adec  all
endif
ifeq ($(MPPCFG_SAMPLE_ADEC2AO),Y)
	make -C sample -f tina.mk TARGET=sample_adec2ao  all
endif
ifeq ($(MPPCFG_SAMPLE_AEC),Y)
	make -C sample -f tina.mk TARGET=sample_aec  all
endif
ifeq ($(MPPCFG_SAMPLE_AENC),Y)
	make -C sample -f tina.mk TARGET=sample_aenc  all
endif
ifeq ($(MPPCFG_SAMPLE_AI),Y)
	make -C sample -f tina.mk TARGET=sample_ai  all
endif
ifeq ($(MPPCFG_SAMPLE_AI2AENC),Y)
	make -C sample -f tina.mk TARGET=sample_ai2aenc  all
endif

ifeq ($(MPPCFG_SAMPLE_AI2AENC2MUXER),Y)
	make -C sample -f tina.mk TARGET=sample_ai2aenc2muxer  all
endif
ifeq ($(MPPCFG_SAMPLE_AO),Y)
	make -C sample -f tina.mk TARGET=sample_ao  all
endif
ifeq ($(MPPCFG_SAMPLE_AO_RESAMPLE_MIXER),Y)
	make -C sample -f tina.mk TARGET=sample_ao_resample_mixer  all
endif

ifeq ($(MPPCFG_SAMPLE_AO2AI_AEC),Y)
	make -C sample -f tina.mk TARGET=sample_ao2ai_aec  all
endif
ifeq ($(MPPCFG_SAMPLE_AO2AI_AEC_RATE_MIXER),Y)
	make -C sample -f tina.mk TARGET=sample_ao2ai_aec_rate_mixer  all
endif
ifeq ($(MPPCFG_SAMPLE_AOSYNC),Y)
	make -C sample -f tina.mk TARGET=sample_aoSync  all
endif
ifeq ($(MPPCFG_SAMPLE_AVMUXER),Y)
	make -C sample -f tina.mk TARGET=sample_avmuxer  all
endif
ifeq ($(CONFIG_mpp_sample_avplayer),y)
	make -C sample -f tina.mk TARGET=sample_avplayer  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX),Y)
	make -C sample -f tina.mk TARGET=sample_demux  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2ADEC),Y)
	make -C sample -f tina.mk TARGET=sample_demux2adec  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2ADEC2AO),Y)
	make -C sample -f tina.mk TARGET=sample_demux2adec2ao  all
endif

ifeq ($(MPPCFG_SAMPLE_DEMUX2VDEC),Y)
	make -C sample -f tina.mk TARGET=sample_demux2vdec  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2VDEC_SAVEFRAME),Y)
	make -C sample -f tina.mk TARGET=sample_demux2vdec_saveFrame  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2VDECSOFT_SAVEFRAME),Y)
	make -C sample -f tina.mk TARGET=sample_demux2vdecsoft_saveFrame  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2VDEC2VO),Y)
	make -C sample -f tina.mk TARGET=sample_demux2vdec2vo  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2VDECSOFT2VO),Y)
	make -C sample -f tina.mk TARGET=sample_demux2vdecsoft2vo  all
endif
ifeq ($(MPPCFG_SAMPLE_DEMUX2VDECDYNROT2VO),Y)
	make -C sample -f tina.mk TARGET=sample_demux2vdecDynRot2vo  all
endif
ifeq ($(MPPCFG_SAMPLE_DIRECTIOREAD),Y)
	make -C sample -f tina.mk TARGET=sample_directIORead  all
endif
ifeq ($(MPPCFG_SAMPLE_DRIVERVIPP),Y)
	make -C sample -f tina.mk TARGET=sample_driverVipp  all
endif

ifeq ($(MPPCFG_SAMPLE_FILE_REPAIR),Y)
	make -C sample -f tina.mk TARGET=sample_file_repair  all
endif
ifeq ($(MPPCFG_SAMPLE_FISH),Y)
	make -C sample -f tina.mk TARGET=sample_fish  all
endif
ifeq ($(MPPCFG_SAMPLE_G2D),Y)
	make -C sample -f tina.mk TARGET=sample_g2d  all
endif
ifeq ($(MPPCFG_SAMPLE_GLOG),Y)
	make -C sample -f tina.mk TARGET=sample_glog  all
endif
ifeq ($(MPPCFG_SAMPLE_HELLO),Y)
	make -C sample -f tina.mk TARGET=sample_hello  all
endif

ifeq ($(MPPCFG_SAMPLE_ISPOSD),Y)
	make -C sample -f tina.mk TARGET=sample_isposd  all
endif
ifeq ($(MPPCFG_SAMPLE_MOTIONDETECT),Y)
	make -C sample -f tina.mk TARGET=sample_MotionDetect  all
endif
ifeq ($(MPPCFG_SAMPLE_MOTOR),Y)
	make -C sample -f tina.mk TARGET=sample_motor  all
endif
ifeq ($(MPPCFG_SAMPLE_MULTI_VI2VENC2MUXER),Y)
	make -C sample -f tina.mk TARGET=sample_multi_vi2venc2muxer  all
endif
ifeq ($(MPPCFG_SAMPLE_MUXER_MULTI_STREAM),Y)
	make -C sample -f tina.mk TARGET=sample_muxer_multi_stream  all
endif
ifeq ($(MPPCFG_SAMPLE_PERSONDETECT),Y)
	make -C sample -f tina.mk TARGET=sample_PersonDetect all
endif
ifeq ($(MPPCFG_SAMPLE_PTHREAD_CANCEL),Y)
	make -C sample -f tina.mk TARGET=sample_pthread_cancel  all
endif
ifeq ($(MPPCFG_SAMPLE_REGION),Y)
	make -C sample -f tina.mk TARGET=sample_region  all
endif
ifeq ($(MPPCFG_SAMPLE_REGION_DETECT),Y)
	make -C sample -f tina.mk TARGET=sample_RegionDetect  all
endif

ifeq ($(MPPCFG_SAMPLE_RTSP),Y)
	make -C sample -f tina.mk TARGET=sample_rtsp  all
endif
ifeq ($(MPPCFG_SAMPLE_SMARTIPC_DEMO),Y)
	make -C sample -f tina.mk TARGET=sample_smartIPC_demo  all
endif
ifeq ($(MPPCFG_SAMPLE_SELECT),Y)
	make -C sample -f tina.mk TARGET=sample_select  all
endif
ifeq ($(MPPCFG_SAMPLE_SOUND_CONTROLER),Y)
	make -C sample -f tina.mk TARGET=sample_sound_controler  all
endif
ifeq ($(MPPCFG_SAMPLE_TIMELAPSE),Y)
	make -C sample -f tina.mk TARGET=sample_timelapse  all
endif
ifeq ($(MPPCFG_SAMPLE_TWINCHN_VIRVI2VENC2CE),Y)
	make -C sample -f tina.mk TARGET=sample_twinchn_virvi2venc2ce  all
endif

ifeq ($(MPPCFG_SAMPLE_UILAYER),Y)
	make -C sample -f tina.mk TARGET=sample_UILayer  all
endif
ifeq ($(MPPCFG_SAMPLE_UVC_VO),Y)
	make -C sample -f tina.mk TARGET=sample_uvc_vo  all
endif
ifeq ($(MPPCFG_SAMPLE_UVC2VDEC_VO),Y)
	make -C sample -f tina.mk TARGET=sample_uvc2vdec_vo  all
endif
ifeq ($(MPPCFG_SAMPLE_UVC2VDENC2VO),Y)
	make -C sample -f tina.mk TARGET=sample_uvc2vdenc2vo  all
endif
ifeq ($(MPPCFG_SAMPLE_UVC2VO),Y)
	make -C sample -f tina.mk TARGET=sample_uvc2vo  all
endif
ifeq ($(MPPCFG_SAMPLE_UVC_VCODEC_VO_UAC),Y)
	make -C sample -f tina.mk TARGET=sample_uvc_vcodec_vo_uac  all
endif
ifeq ($(MPPCFG_SAMPLE_UVC_VI_CODEC),Y)
	make -C sample -f tina.mk TARGET=sample_uvc_vi_codec all
endif

ifeq ($(MPPCFG_SAMPLE_UAC),Y)
	make -C sample -f tina.mk TARGET=sample_uac  all
endif
ifeq ($(MPPCFG_SAMPLE_UVCOUT),Y)
	make -C sample -f tina.mk TARGET=sample_uvcout  all
endif
ifeq ($(MPPCFG_SAMPLE_USBCAMERA),Y)
	make -C sample -f tina.mk TARGET=sample_usbcamera  all
endif
ifeq ($(MPPCFG_SAMPLE_VDEC),Y)
	make -C sample -f tina.mk TARGET=sample_vdec  all
endif
ifeq ($(MPPCFG_SAMPLE_VDECSOFT),Y)
	make -C sample -f tina.mk TARGET=sample_vdecsoft  all
endif
ifeq ($(MPPCFG_SAMPLE_VENC),Y)
	make -C sample -f tina.mk TARGET=sample_venc  all
endif
ifeq ($(MPPCFG_SAMPLE_VENC2MUXER),Y)
	make -C sample -f tina.mk TARGET=sample_venc2muxer  all
endif
ifeq ($(MPPCFG_SAMPLE_VI_G2D),Y)
	make -C sample -f tina.mk TARGET=sample_vi_g2d  all
endif

ifeq ($(MPPCFG_SAMPLE_VI_RESET),Y)
	make -C sample -f tina.mk TARGET=sample_vi_reset  all
endif
ifeq ($(MPPCFG_SAMPLE_VIN_ISP_TEST),Y)
	make -C sample -f tina.mk TARGET=sample_vin_isp_test  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI),Y)
	make -C sample -f tina.mk TARGET=sample_virvi  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2EIS2VENC),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2eis2venc  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2FISH2VENC),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2fish2venc  all
endif

ifeq ($(MPPCFG_SAMPLE_VIRVI2FISH2VO),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2fish2vo  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2VENC),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2venc  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2VENCSYNC),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2vencSync  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2VENC2CE),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2venc2ce  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2VENC2MUXER),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2venc2muxer  all
endif
ifeq ($(MPPCFG_SAMPLE_VIRVI2VO),Y)
	make -C sample -f tina.mk TARGET=sample_virvi2vo  all
endif

ifeq ($(MPPCFG_SAMPLE_VO),Y)
	make -C sample -f tina.mk TARGET=sample_vo  all
endif

ifeq ($(MPPCFG_SAMPLE_PDET),Y)
	make -C sample -f tina.mk TARGET=sample_pdet  all
endif

ifeq ($(MPPCFG_SAMPLE_RECORDER),Y)
	make -C sample -f tina.mk TARGET=sample_recorder  all
endif
ifeq ($(MPPCFG_SAMPLE_CDR_DEMO),Y)
	make -C sample -f tina.mk TARGET=sample_CDR_demo  all
endif
ifeq ($(MPPCFG_SAMPLE_ODET_DEMO), Y)
	make -C sample -f tina.mk TARGET=sample_odet_demo  all
endif
ifeq ($(MPPCFG_SAMPLE_FACEKIT_DEMO), Y)
	make -C sample -f tina.mk TARGET=sample_facekit_demo  all
endif
ifeq ($(MPPCFG_SAMPLE_AI2AO),Y)
	make -C sample -f tina.mk TARGET=sample_ai2ao  all
endif
ifeq ($(MPPCFG_SAMPLE_WEBRTCAEC),Y)
	make -C sample -f tina.mk TARGET=sample_WebRtcAec  all
endif
ifeq ($(MPPCFG_SAMPLE_UVOICEAEC),Y)
	make -C sample -f tina.mk TARGET=sample_UvoiceAec  all
endif
ifeq ($(MPPCFG_SAMPLE_VIDEORESIZER),Y)
	make -C sample -f tina.mk TARGET=sample_VideoResizer  all
endif

endif ## MPPCFG_SAMPLE

	@echo compile eyesee-mpp-middleware done!

InstallDev:
	@echo "install dev of eyesee-mpp-middleware"
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware
	$(CP) -r $(CUR_PATH)/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware
	$(CP) -r $(CUR_PATH)/config $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media
	$(CP) -r $(CUR_PATH)/media/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY
	$(CP) -r $(CUR_PATH)/media/LIBRARY/include_demux $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY
	$(CP) -r $(CUR_PATH)/media/LIBRARY/include_FsWriter $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY
	$(CP) -r $(CUR_PATH)/media/LIBRARY/include_muxer $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY
	$(CP) -r $(CUR_PATH)/media/LIBRARY/include_stream $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY
	if [ -f $(CUR_PATH)/media/utils/libmedia_utils.so ]; then \
		$(CP) $(CUR_PATH)/media/utils/libmedia_utils.so $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/utils/libmedia_utils.a ]; then \
		$(CP) $(CUR_PATH)/media/utils/libmedia_utils.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libstream/libcedarxstream.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libstream/libcedarxstream.so $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libstream/libcedarxstream.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libstream/libcedarxstream.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -f $(CUR_PATH)/media/LIBRARY/libFsWriter/libFsWriter.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libFsWriter/libFsWriter.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/common/libavutil/libffavutil.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/common/libavutil/libffavutil.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/mp3_muxer/libmp3_muxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/mp3_muxer/libmp3_muxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/aac_muxer/libaac_muxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/aac_muxer/libaac_muxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/wav_muxer/libwav_muxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/wav_muxer/libwav_muxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/mp4_muxer/libmp4_muxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/mp4_muxer/libmp4_muxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/mpeg2ts_muxer/libmpeg2ts_muxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/mpeg2ts_muxer/libmpeg2ts_muxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/raw_muxer/libraw_muxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/raw_muxer/libraw_muxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libmuxer/muxers/libmuxers.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libmuxer/muxers/libmuxers.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
endif
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libfilerepair
	$(CP) -r $(CUR_PATH)/media/LIBRARY/libfilerepair/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libfilerepair
	find $(CUR_PATH)/media/LIBRARY/libfilerepair \( -name "libfilerepair.a" -o -name "libfilerepair.so" \) | xargs -I{} \
        $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp
	if [ -d $(CUR_PATH)/media/LIBRARY/libISE ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libISE; \
		$(CP) -r $(CUR_PATH)/media/LIBRARY/libISE/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libISE; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/libISE/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/libISE/out \( -name "*.a" -o -name "*.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/aec_lib ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/aec_lib; \
		if [ -d $(CUR_PATH)/media/LIBRARY/aec_lib/include ]; then \
			$(CP) -r $(CUR_PATH)/media/LIBRARY/aec_lib/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/aec_lib; \
		fi \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -d $(CUR_PATH)/media/LIBRARY/aec_lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/aec_lib/out -name "*.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
endif
	if [ -d $(CUR_PATH)/media/LIBRARY/drc_lib ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/drc_lib; \
		$(CP) -r $(CUR_PATH)/media/LIBRARY/drc_lib/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/drc_lib; \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -d $(CUR_PATH)/media/LIBRARY/drc_lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/drc_lib/out -name "*.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
endif
	if [ -d $(CUR_PATH)/media/LIBRARY/agc_lib ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/agc_lib; \
		if [ -d $(CUR_PATH)/media/LIBRARY/agc_lib/include ]; then \
			$(CP) -r $(CUR_PATH)/media/LIBRARY/agc_lib/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/agc_lib; \
		fi \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -d $(CUR_PATH)/media/LIBRARY/agc_lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/agc_lib/out -name "*.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
endif
	if [ -d $(CUR_PATH)/media/LIBRARY/ans_lib ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/ans_lib; \
		if [ -d $(CUR_PATH)/media/LIBRARY/ans_lib/include ]; then \
			$(CP) -r $(CUR_PATH)/media/LIBRARY/ans_lib/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/ans_lib; \
		fi \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -d $(CUR_PATH)/media/LIBRARY/ans_lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/ans_lib/out -name "*.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
endif
	if [ -d $(CUR_PATH)/media/LIBRARY/libResample ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libResample; \
		$(CP) -r $(CUR_PATH)/media/LIBRARY/libResample/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libResample; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/libResample ]; then \
		find $(CUR_PATH)/media/LIBRARY/libResample \( -name "*.a" -o -name "*.so" \) -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/libAudioVps ]; then \
		mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libAudioVps; \
		$(CP) -r $(CUR_PATH)/media/LIBRARY/libAudioVps/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libAudioVps; \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -d $(CUR_PATH)/media/LIBRARY/libAudioVps/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/libAudioVps/out -name "*.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
endif
	find $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/base \( -name "libcdx_base.a" -o -name "libcdx_base.so" \) -exec $(CP) {} \
        $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libIniParser
	$(CP) -r $(CUR_PATH)/media/LIBRARY/libIniParser/*.h $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/libIniParser
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	$(CP) -r $(CUR_PATH)/media/LIBRARY/libIniParser/libIniParserMpp.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp
endif
	find $(CUR_PATH)/media/LIBRARY/libPlugin/plugin \( -name "libPluginMpp.a" -o -name "libPluginMpp.so" \) -exec $(CP) {} \
		$(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/file/libcdx_file_stream.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/file/libcdx_file_stream.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/http/libcdx_http_stream.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/http/libcdx_http_stream.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/tcp/libcdx_tcp_stream.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/tcp/libcdx_tcp_stream.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
endif
	find $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/base \( -name "libcdx_stream.a" -o -name "libcdx_stream.so" \) \
        -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/aac/libcdx_aac_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/aac/libcdx_aac_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/id3v2/libcdx_id3v2_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/id3v2/libcdx_id3v2_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/mp3/libcdx_mp3_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/mp3/libcdx_mp3_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/mov/libcdx_mov_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/mov/libcdx_mov_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/mpg/libcdx_mpg_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/mpg/libcdx_mpg_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/ts/libcdx_ts_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/ts/libcdx_ts_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/wav/libcdx_wav_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/wav/libcdx_wav_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/amr/libcdx_amr_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/amr/libcdx_amr_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/ape/libcdx_ape_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/ape/libcdx_ape_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/flac/libcdx_flac_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/flac/libcdx_flac_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/ogg/libcdx_ogg_parser.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/ogg/libcdx_ogg_parser.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
endif
	find $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/base \( -name "libcdx_parser.a" -o -name "libcdx_parser.so" \) \
        -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemux/libcedarxdemuxer.a ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemux/libcedarxdemuxer.a $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp; \
	fi
endif
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib
	$(CP) -r $(CUR_PATH)/media/LIBRARY/AudioLib/osal $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib/midware/encoding
	$(CP) -r $(CUR_PATH)/media/LIBRARY/AudioLib/midware/encoding/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib/midware/encoding
	$(CP) $(CUR_PATH)/media/LIBRARY/AudioLib/midware/encoding/*.h $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib/midware/encoding
	find $(CUR_PATH)/media/LIBRARY/AudioLib/midware/encoding -maxdepth 1 \( -name "libcedarx_aencoder.a" -o -name "libcedarx_aencoder.so" \) \
        -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib/midware/decoding
	$(CP) -r $(CUR_PATH)/media/LIBRARY/AudioLib/midware/decoding/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/AudioLib/midware/decoding
	find $(CUR_PATH)/media/LIBRARY/AudioLib/midware/decoding -maxdepth 1 \( -name "libadecoder.a" -o -name "libadecoder.so" \) \
        -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	if [ -d $(CUR_PATH)/media/LIBRARY/AudioLib/lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/AudioLib/lib/out -name "*.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
ifeq ($(MPPCFG_COMPILE_STATIC_LIB), Y)
	if [ -d $(CUR_PATH)/media/LIBRARY/AudioLib/lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/AudioLib/lib/out -name "*.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
endif
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/textEncLib
	if [ -d $(CUR_PATH)/media/LIBRARY/textEncLib/include ]; then \
		$(CP) -r $(CUR_PATH)/media/LIBRARY/textEncLib/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/media/LIBRARY/textEncLib; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/textEncLib ]; then \
		find $(CUR_PATH)/media/LIBRARY/textEncLib -maxdepth 1 \( -name "libcedarx_tencoder.a" -o -name "libcedarx_tencoder.so" \) \
            -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	find $(CUR_PATH)/media/librender -maxdepth 1 \( -name "libcedarxrender.a" -o -name "libcedarxrender.so" \) \
        -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_vi.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_isp.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_ise.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_eis.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_vo.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_uvc.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media/component -maxdepth 1 -name "libmpp_component.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmedia_mpp.so" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libaw_mpp.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/MallocMonitor
	$(CP) -r $(CUR_PATH)/MallocMonitor/include $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/MallocMonitor
	find $(CUR_PATH)/MallocMonitor -maxdepth 1 -name "libMallocMonitor.a" -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	mkdir -p $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/sample/configfileparser
	$(CP) -r $(CUR_PATH)/sample/configfileparser/*.h $(CUR_INSTALLDEV_DIR)/usr/include/eyesee-mpp/middleware/sample/configfileparser
	find $(CUR_PATH)/sample/configfileparser -maxdepth 1 \( -name "libsample_confparser.a" -o -name "libsample_confparser.so" \) \
        -exec $(CP) {} $(CUR_INSTALLDEV_DIR)/usr/lib/eyesee-mpp \;
	@echo "install dev of eyesee-mpp-middleware done!"

install:
	@echo "install of eyesee-mpp-middleware"
	mkdir -p $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp
	mkdir -p $(CUR_INSTALL_DIR)/usr/bin
	if [ -f $(CUR_PATH)/media/utils/libmedia_utils.so ]; then \
		$(CP) $(CUR_PATH)/media/utils/libmedia_utils.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libstream/libcedarxstream.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libstream/libcedarxstream.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libfilerepair/libfilerepair.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libfilerepair/libfilerepair.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/libISE/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/libISE/out -name "*.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	mkdir -p $(CUR_INSTALL_DIR)/etc
	if [ -d $(CUR_PATH)/media/LIBRARY/libPlugin/config/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/libPlugin/config/out -name "cedarx.conf" -exec $(CP) {} $(CUR_INSTALL_DIR)/etc \;; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libPlugin/plugin/libPluginMpp.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libPlugin/plugin/libPluginMpp.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/base/libcdx_base.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/base/libcdx_base.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/base/libcdx_stream.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/stream/base/libcdx_stream.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -f $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/base/libcdx_parser.so ]; then \
		$(CP) $(CUR_PATH)/media/LIBRARY/libdemuxer/libcore/parser/base/libcdx_parser.so $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/AudioLib/lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/AudioLib/lib/out -name "*.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	find $(CUR_PATH)/media/LIBRARY/AudioLib/midware/encoding -maxdepth 1 -name "libcedarx_aencoder.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media/LIBRARY/AudioLib/midware/decoding -maxdepth 1 -name "libadecoder.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	if [ -d $(CUR_PATH)/media/LIBRARY/aec_lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/aec_lib/out -name "*.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/ans_lib/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/ans_lib/out -name "*.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi

	if [ -d $(CUR_PATH)/media/LIBRARY/textEncLib ]; then \
		find $(CUR_PATH)/media/LIBRARY/textEncLib -maxdepth 1 -name "libcedarx_tencoder.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/libResample ]; then \
		find $(CUR_PATH)/media/LIBRARY/libResample -name "*.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	if [ -d $(CUR_PATH)/media/LIBRARY/libAudioVps/out ]; then \
		find $(CUR_PATH)/media/LIBRARY/libAudioVps/out -name "*.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;; \
	fi
	find $(CUR_PATH)/media/librender -maxdepth 1 -name "libcedarxrender.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_vi.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_isp.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_ise.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_eis.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_vo.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmpp_uvc.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media/component -maxdepth 1 -name "libmpp_component.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/media -maxdepth 1 -name "libmedia_mpp.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;
	find $(CUR_PATH)/sample/configfileparser -maxdepth 1 -name "libsample_confparser.so" -exec $(CP) {} $(CUR_INSTALL_DIR)/usr/lib/eyesee-mpp \;

	@echo "install of eyesee-mpp-middleware done!"

clean:
	@echo ==================================================
	@echo clean eyesee-mpp-middleware
	@echo ==================================================
	make -C media/utils -f tina.mk                                clean
	make -C media/LIBRARY/libstream -f tina.mk                    clean
	make -C media/LIBRARY/libFsWriter -f tina.mk                  clean
	make -C media/LIBRARY/libmuxer/common/libavutil -f tina.mk    clean
	make -C media/LIBRARY/libmuxer/mp3_muxer -f tina.mk           clean
	make -C media/LIBRARY/libmuxer/aac_muxer -f tina.mk           clean
	make -C media/LIBRARY/libmuxer/wav_muxer -f tina.mk           clean
	make -C media/LIBRARY/libmuxer/mp4_muxer -f tina.mk           clean
	make -C media/LIBRARY/libmuxer/mpeg2ts_muxer -f tina.mk       clean
	make -C media/LIBRARY/libmuxer/raw_muxer -f tina.mk           clean
	make -C media/LIBRARY/libmuxer/muxers -f tina.mk              clean
	make -C media/LIBRARY/libfilerepair/ -f tina.mk               clean
	make -C media/LIBRARY/libISE -f tina.mk                       clean
	make -C media/LIBRARY/libPlugin/config -f tina.mk   clean
	make -C media/LIBRARY/libPlugin/plugin                  -f tina.mk  clean
	make -C media/LIBRARY/libIniParser                      -f tina.mk  clean
	make -C media/LIBRARY/libdemuxer/libcore/base -f tina.mk clean
#	make -C media/LIBRARY/libdemuxer/libcore/common -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/stream/file -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/stream/http -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/stream/tcp -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/stream/base -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/aac -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/id3v2 -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/mp3 -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/mov -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/mpg -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/ts -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/wav -f tina.mk clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/ogg -f tina.mk  clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/ape -f tina.mk  clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/flac -f tina.mk  clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/amr -f tina.mk  clean
	make -C media/LIBRARY/libdemuxer/libcore/parser/base -f tina.mk clean
	make -C media/LIBRARY/libdemux -f tina.mk                     clean
	make -C media/LIBRARY/AudioLib/lib -f tina.mk       clean
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/audio_3a_libs -f tina.mk clean
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/ans_nosc -f tina.mk clean
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/agc_float_lib -f tina.mk clean
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/drc_lib_debug -f tina.mk clean
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/libAudioVpsDebug -f tina.mk clean
#	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/g726 -f tina.mk   clean
	make -C media/LIBRARY/aec_lib -f tina.mk clean
	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/drc_lib -f tina.mk clean
	make -C media/LIBRARY/agc_lib -f tina.mk clean
	make -C media/LIBRARY/ans_lib -f tina.mk clean
	make -C media/LIBRARY/libResample -f tina.mk clean
	PACKAGE_TOP=$(CUR_PATH) make -C media/LIBRARY/libAudioVps -f tina.mk clean
	make -C media/LIBRARY/AudioLib/midware/encoding -f tina.mk clean
	make -C media/LIBRARY/textEncLib -f tina.mk clean
	make -C media/LIBRARY/AudioLib/midware/decoding -f tina.mk clean
	make -C media/librender -f tina.mk                            clean
	make -C media -f tina_mpp_vi.mk                     clean
	make -C media -f tina_mpp_isp.mk                    clean
	make -C media -f tina_mpp_ise.mk                    clean
	make -C media -f tina_mpp_eis.mk                    clean
	make -C media -f tina_mpp_vo.mk                     clean
	make -C media -f tina_mpp_uvc.mk                    clean
	make -C media/component -f tina.mk                            clean
	make -C media -f tina.mk                                      clean
#	make -C media/isp_tool                              clean
	make -C media -f tina_mpp_static.mk                 clean

	make -C MallocMonitor -f tina.mk  clean
	make -C sample/configfileparser -f tina.mk  clean

	make -C sample -f tina.mk TARGET=sample_vencRecreate  clean
	make -C sample -f tina.mk TARGET=sample_takePicture  clean
	make -C sample -f tina.mk TARGET=sample_multi_takePicture  clean
	make -C sample -f tina.mk TARGET=sample_identifyQRCode  clean
	make -C sample -f tina.mk TARGET=sample_vencGdcZoom  clean

	make -C sample -f tina.mk TARGET=sample_pdet  clean

	make -C sample -f tina.mk TARGET=sample_OnlineVenc  clean
	make -C sample -f tina.mk TARGET=sample_vencQpMap  clean
	make -C sample -f tina.mk TARGET=sample_EncppGdcOffline  clean
	make -C sample -f tina.mk TARGET=sample_virvi2vo_zoom  clean
	make -C sample -f tina.mk TARGET=sample_CodecParallel  clean

	make -C sample -f tina.mk TARGET=sample_adec  clean
	make -C sample -f tina.mk TARGET=sample_adec2ao  clean
	make -C sample -f tina.mk TARGET=sample_aec  clean
	make -C sample -f tina.mk TARGET=sample_aenc  clean
	make -C sample -f tina.mk TARGET=sample_ai  clean
	make -C sample -f tina.mk TARGET=sample_ai2aenc  clean

	make -C sample -f tina.mk TARGET=sample_ai2aenc2muxer  clean
	make -C sample -f tina.mk TARGET=sample_ao  clean
	make -C sample -f tina.mk TARGET=sample_ao_resample_mixer  clean

	make -C sample -f tina.mk TARGET=sample_ao2ai_aec  clean
	make -C sample -f tina.mk TARGET=sample_ao2ai_aec_rate_mixer  clean
	make -C sample -f tina.mk TARGET=sample_aoSync clean
	make -C sample -f tina.mk TARGET=sample_avmuxer clean
	make -C sample -f tina.mk TARGET=sample_avplayer clean
	make -C sample -f tina.mk TARGET=sample_demux  clean
	make -C sample -f tina.mk TARGET=sample_demux2adec  clean
	make -C sample -f tina.mk TARGET=sample_demux2adec2ao  clean

	make -C sample -f tina.mk TARGET=sample_demux2vdec  clean
	make -C sample -f tina.mk TARGET=sample_demux2vdec_saveFrame  clean
	make -C sample -f tina.mk TARGET=sample_demux2vdecsoft_saveFrame  clean
	make -C sample -f tina.mk TARGET=sample_demux2vdec2vo  clean
	make -C sample -f tina.mk TARGET=sample_demux2vdecsoft2vo  clean
	make -C sample -f tina.mk TARGET=sample_demux2vdecDynRot2vo  clean
	make -C sample -f tina.mk TARGET=sample_directIORead  clean
	make -C sample -f tina.mk TARGET=sample_driverVipp  clean

	make -C sample -f tina.mk TARGET=sample_file_repair  clean
	make -C sample -f tina.mk TARGET=sample_fish  clean
	make -C sample -f tina.mk TARGET=sample_g2d  clean
	make -C sample -f tina.mk TARGET=sample_glog  clean
	make -C sample -f tina.mk TARGET=sample_hello  clean

	make -C sample -f tina.mk TARGET=sample_isposd  clean
	make -C sample -f tina.mk TARGET=sample_MotionDetect  clean
	make -C sample -f tina.mk TARGET=sample_motor  clean
	make -C sample -f tina.mk TARGET=sample_multi_vi2venc2muxer  clean
	make -C sample -f tina.mk TARGET=sample_muxer_multi_stream  clean
	make -C sample -f tina.mk TARGET=sample_PersonDetect clean
	make -C sample -f tina.mk TARGET=sample_pthread_cancel  clean
	make -C sample -f tina.mk TARGET=sample_region  clean
	make -C sample -f tina.mk TARGET=sample_RegionDetect  clean

	make -C sample -f tina.mk TARGET=sample_rtsp  clean
	make -C sample -f tina.mk TARGET=sample_smartIPC_demo  clean
	make -C sample -f tina.mk TARGET=sample_select  clean
	make -C sample -f tina.mk TARGET=sample_sound_controler  clean
	make -C sample -f tina.mk TARGET=sample_timelapse  clean
	make -C sample -f tina.mk TARGET=sample_twinchn_virvi2venc2ce  clean

	make -C sample -f tina.mk TARGET=sample_UILayer  clean
	make -C sample -f tina.mk TARGET=sample_uvc_vo  clean
	make -C sample -f tina.mk TARGET=sample_uvc2vdec_vo  clean
	make -C sample -f tina.mk TARGET=sample_uvc2vdenc2vo  clean
	make -C sample -f tina.mk TARGET=sample_uvc2vo  clean
	make -C sample -f tina.mk TARGET=sample_uvc_vcodec_vo_uac  clean
	make -C sample -f tina.mk TARGET=sample_uvc_vi_codec clean

	make -C sample -f tina.mk TARGET=sample_uac  clean
	make -C sample -f tina.mk TARGET=sample_uvcout  clean
	make -C sample -f tina.mk TARGET=sample_usbcamera  clean
	make -C sample -f tina.mk TARGET=sample_vdec  clean
	make -C sample -f tina.mk TARGET=sample_venc  clean
	make -C sample -f tina.mk TARGET=sample_venc2muxer  clean
	make -C sample -f tina.mk TARGET=sample_vi_g2d  clean

	make -C sample -f tina.mk TARGET=sample_vi_reset  clean
	make -C sample -f tina.mk TARGET=sample_vin_isp_test  clean
	make -C sample -f tina.mk TARGET=sample_virvi  clean
	make -C sample -f tina.mk TARGET=sample_virvi2eis2venc  clean
	make -C sample -f tina.mk TARGET=sample_virvi2fish2venc  clean

	make -C sample -f tina.mk TARGET=sample_virvi2fish2vo  clean
	make -C sample -f tina.mk TARGET=sample_virvi2venc  clean
	make -C sample -f tina.mk TARGET=sample_virvi2vencSync clean
	make -C sample -f tina.mk TARGET=sample_virvi2venc2ce  clean
	make -C sample -f tina.mk TARGET=sample_virvi2venc2muxer  clean
	make -C sample -f tina.mk TARGET=sample_virvi2vo  clean

	make -C sample -f tina.mk TARGET=sample_vo  clean

	make -C sample -f tina.mk TARGET=sample_recorder clean
	make -C sample -f tina.mk TARGET=sample_CDR_demo  clean
	make -C sample -f tina.mk TARGET=sample_odet_demo  clean
	make -C sample -f tina.mk TARGET=sample_facekit_demo  clean
	make -C sample -f tina.mk TARGET=sample_ai2ao clean
	make -C sample -f tina.mk TARGET=sample_WebRtcAec  clean
	make -C sample -f tina.mk TARGET=sample_UvoiceAec  clean
	make -C sample -f tina.mk TARGET=sample_VideoResizer  clean

	rm -rf $(CUR_INSTALLDEV_DIR)
	rm -rf $(CUR_INSTALL_DIR)

	@echo clean eyesee-mpp-middleware done!

