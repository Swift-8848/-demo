SUBDIRS =

EXTRA_LTLIBRARIES = libaudiohw.la

libaudiohw_la_SOURCES = audio_hw.c

if ENABLE_HW_PCM
libaudiohw_la_SOURCES += as_pcm.c
endif

if ENABLE_HW_AMP
libaudiohw_la_SOURCES += as_amp.c
endif

if ENABLE_HW_BT
libaudiohw_la_SOURCES += as_bt.c
endif

if ENABLE_HW_USB
libaudiohw_la_SOURCES += as_usb.c
endif

if ENABLE_HW_SWEQ
libaudiohw_la_SOURCES += as_equal.c
endif

if ENABLE_HW_EQ
if ENABLE_HW_DRC
libaudiohw_la_SOURCES += as_eq_drc.c
endif
endif

if ENABLE_PARSE_PARAMS
libaudiohw_la_SOURCES += as_hw_parse_params.c
endif

noinst_HEADERS = local_audio_hw.h
all: libaudiohw.la

AM_CPPFLAGS=-I$(top_srcdir)/include
