-include $(TOPDIR)/rules.mk
-include $(INCLUDE_DIR)/package.mk
-include $(BUILD_DIR)/package.mk

LOCAL_TARGET_BIN := chatbox_volcengite

SRC_DIRS := \
	./src \
	./src/utility

SRCCS := $(foreach dir, $(SRC_DIRS), $(wildcard $(dir)/*.c))

INCLUDE_DIRS := \
	./include

LIB_SEARCH_PATHS := \
	./lib \
	$(STAGING_DIR)/lib \
	$(STAGING_DIR)/usr/lib

LOCAL_SHARED_LIBS :=
LOCAL_MPP_SHARED_LIBS :=
LOCAL_MPP_STATIC_LIBS :=

LOCAL_SHARED_LIBS += \
	libcrypto \
	libssl \
	libcjson \
	librws \
	libVolcEngineRTCLite

LOCAL_STATIC_LIBS+= \
	libstdopus

INCLUDE_DIRS += \
	$(CONFIG_PREFIX)/usr/include \
	$(STAGING_DIR)/usr/include \
	$(STAGING_DIR)/usr/include/cjson \
	$(STAGING_DIR)/usr/include/opus

-include mpp_config.mk

ifeq ($(CHATBOX_VOLCENGITE_VISION),y)
APP_CFLAGS += -DCHATBOX_VOLCENGITE_VISION=1
endif

ifeq ($(CHATBOX_VOLCENGITE_LOCAL_PREVIEW),y)
APP_CFLAGS += -DCHATBOX_VOLCENGITE_LOCAL_PREVIEW=1
endif

#generate include directory flags for gcc.
inc_paths := $(foreach inc,$(filter-out -I%,$(INCLUDE_DIRS)),$(addprefix -I, $(inc))) $(filter -I%, $(INCLUDE_DIRS))
#Extra flags to give to the C compiler
LOCAL_CFLAGS := $(APP_CFLAGS) $(CFLAGS) $(CEDARX_EXT_CFLAGS) $(inc_paths) \
	-fPIC -Wall -Wno-unused-but-set-variable -Wno-unused-variable -Wno-unused-label \
	-Wno-unused-function
#Extra flags to give to the C++ compiler
LOCAL_CXXFLAGS := $(CXXFLAGS) $(CEDARX_EXT_CFLAGS) $(inc_paths) -fPIC -Wall -Wno-unused-but-set-variable -Wno-unused-variable -Wno-unused-label -Wno-unused-function
#Extra flags to give to the C preprocessor and programs that use it (the C and Fortran compilers).
LOCAL_CPPFLAGS := $(CPPFLAGS)
#target device arch: x86, arm
LOCAL_TARGET_ARCH := $(ARCH)
#Extra flags to give to compilers when they are supposed to invoke the linker,‘ld’.
LOCAL_LDFLAGS := $(LDFLAGS)

empty:=
space:= $(empty) $(empty)

LOCAL_BIN_LDFLAGS := $(LOCAL_LDFLAGS) \
	$(patsubst %,-L%,$(LIB_SEARCH_PATHS)) \
	-Wl,-rpath-link=$(subst $(space),:,$(strip $(LIB_SEARCH_PATHS))) \
	-Wl,-Bstatic \
	-Wl,--start-group $(foreach n, $(LOCAL_STATIC_LIBS), -l$(patsubst lib%,%,$(patsubst %.a,%,$(notdir $(n))))) -Wl,--end-group \
	-Wl,-Bdynamic \
	$(foreach y, $(LOCAL_SHARED_LIBS), -l$(patsubst lib%,%,$(patsubst %.so,%,$(notdir $(y)))))
#-Wl,--whole-archive \
#-Wl,--no-whole-archive \

LOCAL_CFLAGS += -ffunction-sections -fdata-sections
LOCAL_BIN_LDFLAGS += -Wl,--gc-sections

#generate object files
OBJS := $(SRCCS:%=%.o) #OBJS=$(patsubst %,%.o,$(SRCCS))
DEPEND_LIBS := $(wildcard $(foreach p, $(patsubst %/,%,$(LIB_SEARCH_PATHS)), \
							$(addprefix $(p)/, \
								$(foreach y,$(LOCAL_SHARED_LIBS),$(patsubst %,%.so,$(patsubst %.so,%,$(notdir $(y))))) \
								$(foreach n,$(LOCAL_STATIC_LIBS),$(patsubst %,%.a,$(patsubst %.a,%,$(notdir $(n))))) \
							) \
							) \
				)

.PHONY: all
all: $(LOCAL_TARGET_BIN)
	@echo "build $(LOCAL_TARGET_BIN) done"

$(LOCAL_TARGET_BIN): $(OBJS) $(DEPEND_LIBS)
	$(CXX) $(OBJS) $(LOCAL_BIN_LDFLAGS) -o $@

$(filter %.c.o, $(OBJS)): %.o: %
	$(CC) $(LOCAL_CFLAGS) $(LOCAL_CPPFLAGS) -MD -MP -MF $(@:%=%.d) -c -o $@ $<

.PHONY: clean
clean:
	-rm -rf $(OBJS) $(OBJS:%=%.d) $(LOCAL_TARGET_BIN)

#add *.h prerequisites
-include $(OBJS:%=%.d)
