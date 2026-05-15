LOCAL_PATH := ./
LIB= ./libstdopus.a

$(warning "$(LOCAL_PATH)")

TEMP_SRC_CELT = \
   $(notdir $(wildcard $(LOCAL_PATH)/celt/*.c))

LIBSRC = \
   $(addprefix celt/, $(TEMP_SRC_CELT))

TEMP_SRC_OPUS = \
   $(notdir $(wildcard $(LOCAL_PATH)/opus/*.c))

LIBSRC += \
   $(addprefix opus/, $(TEMP_SRC_OPUS))

TEMP_SRC_SILK = \
   $(notdir $(wildcard $(LOCAL_PATH)/silk/*.c))

LIBSRC += \
   $(addprefix silk/, $(TEMP_SRC_SILK))


TEMP_SRC_SILK_FIXED = \
   $(notdir $(wildcard $(LOCAL_PATH)/silk/fixed/*.c))

LIBSRC += \
   $(addprefix silk/fixed/, $(TEMP_SRC_SILK_FIXED))

TEMP_SRC_OPUS_FLOAT = \
   $(notdir $(wildcard $(LOCAL_PATH)/opus/opus_src_float/*.c))

LIBSRC += \
   $(addprefix opus/opus_src_float/, $(TEMP_SRC_OPUS_FLOAT))


$(warning "TEMP_SRC_CELT : $(TEMP_SRC_CELT)")
$(warning "TEMP_SRC_OPUS : $(TEMP_SRC_OPUS)")
$(warning "TEMP_SRC_SILK : $(TEMP_SRC_SILK)")
$(warning "TEMP_SRC_SILK_FIXED : $(TEMP_SRC_SILK_FIXED)")
$(warning "TEMP_SRC_OPUS_FLOAT : $(TEMP_SRC_OPUS_FLOAT)")

INCLUDES+= -I./ \
		   -I./celt_header/ \
		   -I./opus_header/ \
		   -I./silk_header/ \
		   -I./silk_header/fixed

OFLAGS= -Wall -D__OS_LINUX -DUSE_ALLOCA -DHAVE_CONFIG_H -DOPUS_BUILD -DFIXED_POINT
OFLAGS+=-O1 -fPIC

BUILDPATH = .
LIBOBJ = $(addprefix $(BUILDPATH)/, $(addsuffix .o ,$(basename $(LIBSRC))))
LIB_D_OBJ = $(addprefix $(BUILDPATH)/, $(addsuffix .d ,$(basename $(LIBSRC))))

$(warning "LIBOBJ : $(LIBOBJ)")

LoadFlags =

## define commands for make, sush as all, clean
.PHONY: install clean cleanall
install: $(LIB)
	cp -t $(LIB_PATCH) $^

clean:
	rm -f $(LIB) $(LIBOBJ) $(LIB_D_OBJ)

$(LIB):$(LIBOBJ)
	$(AR) -rcs $@ $^

$(LIBOBJ): %.o:%.c
	$(CC) $(CFLAGS) $(INCLUDES) $(OFLAGS) -o $@ -c $<

all: $(LIB)
