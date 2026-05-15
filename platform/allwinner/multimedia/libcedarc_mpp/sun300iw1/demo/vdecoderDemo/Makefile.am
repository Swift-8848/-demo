
include $(top_srcdir)/Makefile.inc

bin_PROGRAMS = vdecoderdemo

vdecoderdemo_SOURCES =  vdecoderDemo.c rawStreamParser.c

vdecoderdemo_CFLAGS = $(CFLAGS_CDXG)
#jpegdemo_CPPFLAGS = $(CPPFLAGS_CDXG)
LOCAL_INCLUDE = -I$(top_srcdir) \
		-I$(top_srcdir)/libcore/base/include \
		-I$(top_srcdir)/libcore/stream/include \
		-I$(top_srcdir)/libcore/parser/include \
		-I$(top_srcdir)/libcore/common/iniparser \
		-I$(top_srcdir)/external/include/adecoder \
 		-I$(top_srcdir)/external/include \
		-I$(top_srcdir)/../libcedarc/include \
		-I$(top_srcdir)/../libcedarc/base/include

vdecoderdemo_CFLAGS += $(LOCAL_INCLUDE)

vdecoderdemo_LDFLAGS = $(LDFLAGS_CDXG)

vdecoderdemo_LDFLAGS += $(top_srcdir)/base/libcdc_base.la \
                        $(top_srcdir)/ve/libVE.la \
                        $(top_srcdir)/memory/libMemAdapter.la \
                        $(top_srcdir)/vdecoder/libvdecoder.la \
                        $(top_srcdir)/vdecoder/videoengine/libvideoengine.la                        

LOCAL_LIB = -lpthread -lm -lrt                        

vdecoderdemo_LDFLAGS += $(LOCAL_LIB)

