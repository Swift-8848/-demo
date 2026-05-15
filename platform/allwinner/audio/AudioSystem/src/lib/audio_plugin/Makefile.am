SUBDIRS =

EXTRA_LTLIBRARIES = libaudioplugin.la

if ENABLE_PLUGIN
libaudioplugin_la_SOURCES = audio_plugin.c
else
libaudioplugin_la_SOURCES = empty_audio_plugin.c
endif

if ENABLE_PLUGIN_BITCONVERT
libaudioplugin_la_SOURCES += bits_convert.c
endif

if ENABLE_PLUGIN_CHANNELMAP
libaudioplugin_la_SOURCES += channels_map.c
endif

if ENABLE_PLUGIN_RATE
libaudioplugin_la_SOURCES += resample.c
endif

if ENABLE_PLUGIN_SOFTVOL
libaudioplugin_la_SOURCES += softvolume.c
endif

if ENABLE_PLUGIN_MIXERCTL
libaudioplugin_la_SOURCES += mixer_control.c
endif

if ENABLE_PARSE_PARAMS
libaudioplugin_la_SOURCES += as_plugin_parse_params.c
endif

all: libaudioplugin.la

AM_CPPFLAGS=-I$(top_srcdir)/include
