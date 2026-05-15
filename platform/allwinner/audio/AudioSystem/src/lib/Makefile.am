EXTRA_DIST=ChangeLog

lib_LTLIBRARIES = libaudiosystem.la

libaudiosystem_la_SOURCES = AudioSystemDebug.c

SUBDIRS = audio_hw
libaudiosystem_la_LIBADD = audio_hw/libaudiohw.la

SUBDIRS += audio_plugin
libaudiosystem_la_LIBADD += audio_plugin/libaudioplugin.la

libaudiosystem_la_LIBADD += -laudiosystem_core

libaudiosystem_la_LIBADD += @AUDIOSYSTEM_DEPLIBS@

if ENABLE_PARSE_PARAMS
libaudiosystem_la_LIBADD += -ljson-c
endif

libaudiosystem_la_LDFLAGS = -Wl $(LDFLAGS_NOUNDEFINED) -L./libs/$(host)

audio_hw/libaudiohw.la:
	$(MAKE) -C audio_hw libaudiohw.la

audio_plugin/libaudioplugin.la:
	$(MAKE) -C audio_plugin libaudioplugin.la

AM_CPPFLAGS=-I$(top_srcdir)/include
