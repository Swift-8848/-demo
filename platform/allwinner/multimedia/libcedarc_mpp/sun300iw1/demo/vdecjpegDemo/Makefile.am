
include $(top_srcdir)/Makefile.inc

bin_PROGRAMS = jpegdemo

jpegdemo_SOURCES =  \
            jpegdecodedemo.c \
            jpegdecode.c

jpegdemo_CFLAGS = $(CFLAGS_CDCG)
LOCAL_INCLUDE = -I$(top_srcdir) \
        -I$(top_srcdir)/base/include \
        -I$(top_srcdir)/include

jpegdemo_CFLAGS += $(LOCAL_INCLUDE)

jpegdemo_LDFLAGS = $(LDFLAGS_CDCG)

LOCAL_LIB = -pthread -lm -ldl

jpegdemo_LDFLAGS += $(top_srcdir)/base/libcdc_base.la \
                        $(top_srcdir)/ve/libVE.la \
                        $(top_srcdir)/memory/libMemAdapter.la \
                        $(top_srcdir)/vdecoder/libvdecoder.la \
                        $(top_srcdir)/vdecoder/videoengine/libvideoengine.la \
                        $(top_srcdir)/vdecoder/videoengine/mjpegplus/libawmjpegplus.la

jpegdemo_LDFLAGS += $(LOCAL_LIB)