AM_CPPFLAGS = -I$(top_srcdir)/include
LDADD = $(top_builddir)/src/lib/libaudiosystem.la
LDADD += -L$(top_builddir)/src/lib/libs/$(host) -lm  -laudiosystem_core
# LDFLAGS = -static
# CFLAGS += -g -Wall

bin_PROGRAMS = astest
astest_SOURCES = as_test.c
