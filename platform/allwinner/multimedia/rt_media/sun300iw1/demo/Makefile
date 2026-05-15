-include $(TOPDIR)/.config

CFLAGS := $(CFLAGS0) -c -fPIC -Wall -Wno-pointer-sign
ifeq ($(CONFIG_rt_media_demo_log_use_printf),y)
CFLAGS += -DCONFIG_LOG_TOOL=0#LOG_TOOL_PRINTF, defined in [aw_log.h]
endif
ifeq ($(CONFIG_rt_media_demo_log_use_glog),y)
CFLAGS += -DCONFIG_LOG_TOOL=1#LOG_TOOL_GLOG, defined in [aw_log.h]
endif

CROSS_COMPILE =

CC ?= $(CROSS_COMPILE)gcc

SRCS := \
	aw_log.c \
	demo_encoder.c \
	demo_force_i_frame.c \
	demo_get_yuv.c \
	demo_motion_search.c \
	demo_orl.c \
	demo_osd.c \
	demo_reset_size.c \
	demo_roi.c \
	demo_video_in.c \
	demo_isp_api.c \
	demo_pdet.c \
	demo_random.c

INCLUDE_DIRS := \
	$(LINUX_USER_HEADERS)/include \
	$(LINUX_USER_HEADERS)/include/bsp \
	../api_adapter \
	./common \
	$(STAGING_DIR)/usr/include \
	$(STAGING_DIR)/usr/include/pdet

ifeq ($(CONFIG_rt_media_demo_compile_static), y)
LOCAL_STATIC_LIBS := \
	libpthread \
	libm \
	libc \
	libgcc_eh \
	libsupc++ \
	libstdc++ \
	libawion \
	librt_media \
	librt_aiservice_pdet \
	libnn_p \
	libnn_qt_dq_p \
	libaw_person_det_nn_v821 \
	libaw_person_det_v821 \
	libaw_utilities_standalone_v821 \
	libMotionDetect

LOCAL_SHARED_LIBS :=
else
LOCAL_STATIC_LIBS := \
	librt_aiservice_pdet \
	libnn_p \
	libnn_qt_dq_p \
	libaw_person_det_nn_v821 \
	libaw_person_det_v821 \
	libaw_utilities_standalone_v821 \
	libMotionDetect

LOCAL_SHARED_LIBS := \
	libpthread \
	libm \
	libsupc++ \
	libstdc++ \
	libawion \
	librt_media
endif
ifeq ($(CONFIG_rt_media_venc_param_debug),y)
	LOCAL_SHARED_LIBS += libexpat
endif
LOCAL_SHARED_LIBS += liblog
$(warning "COMPILE_STATIC_FLAG is : $(CONFIG_rt_media_demo_compile_static)")

space:= $(empty) $(empty)
LIB_SEARCH_PATHS := \
	../api_adapter \
	./common \
	$(STAGING_DIR)/usr/lib \
	$(STAGING_DIR)/usr/lib/pdet


INC_PATHS := $(foreach inc,$(filter-out -I%,$(INCLUDE_DIRS)),$(addprefix -I, $(inc))) $(filter -I%, $(INCLUDE_DIRS))

OBJECTS=$(SRCS:.c=.o)
DEPS=$(OBJECTS:%=%.d)


TARGET_DEMOS := \
	demo_video_in \
	demo_roi \
	demo_force_i_frame \
	demo_motion_search \
	demo_encoder \
	demo_get_yuv \
	demo_osd \
	demo_orl \
	demo_reset_size \
	demo_isp_api \
	demo_random

ifeq ($(CONFIG_rt_media_demo_pdet),y)
	TARGET_DEMOS += demo_pdet
endif

all: $(TARGET_DEMOS)

-include $(DEPS)

ifeq ($(CONFIG_rt_media_demo_compile_static), y)

$(warning "****compile static lib ****")
demo_video_in: demo_video_in.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_roi: demo_roi.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_force_i_frame: demo_force_i_frame.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_motion_search: demo_motion_search.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_encoder: demo_encoder.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_get_yuv: demo_get_yuv.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_osd: demo_osd.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_orl: demo_orl.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_reset_size: demo_reset_size.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_isp_api: demo_isp_api.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_pdet: demo_pdet.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_random: demo_random.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

else

$(warning "****compile share lib ****")
demo_video_in: demo_video_in.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_roi: demo_roi.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_force_i_frame: demo_force_i_frame.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_motion_search: demo_motion_search.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_encoder: demo_encoder.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_get_yuv: demo_get_yuv.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_osd: demo_osd.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_orl: demo_orl.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_reset_size: demo_reset_size.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_isp_api: demo_isp_api.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_pdet: demo_pdet.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
		-Wl,-Bstatic \
		-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
		-Wl,-Bdynamic \
		$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

demo_random: demo_random.o aw_log.o
	$(CC) $^ $(patsubst %,-L%,$(LIB_SEARCH_PATHS)) $(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y))))) -o $@

endif

.c.o:
	$(CC) $(CFLAGS) $< $(INC_PATHS) -MD -MF $(@:%=%.d) -MP

clean:
	-rm $(LIB) $(OBJECTS) $(DEPS) $(TARGET_DEMOS)
