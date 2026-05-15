AM_CPPFLAGS = -I$(top_srcdir)/include
LDADD = $(top_builddir)/src/lib/libaudiosystem.la
LDADD += -L$(top_builddir)/src/lib/libs/$(host) -laudiosystem_core
# LDFLAGS = -static
# CFLAGS += -g -Wall

bin_PROGRAMS = asloop
asloop_SOURCES = as_loop.c
