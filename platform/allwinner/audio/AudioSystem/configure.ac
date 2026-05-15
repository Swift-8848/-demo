#                                               -*- Autoconf -*-
# Process this file with autoconf to produce a configure script.

AC_PREREQ([2.69])
AC_INIT([FULL-PACKAGE-NAME], [VERSION], [BUG-REPORT-ADDRESS])
AC_CONFIG_SRCDIR([include/AudioTrack.h])
AC_CONFIG_HEADERS([include/config.h])

AM_INIT_AUTOMAKE
LT_INIT

# Checks for programs.
AC_PROG_CXX
AC_PROG_AWK
AC_PROG_CC
AC_PROG_CPP
AC_PROG_INSTALL
AC_PROG_LN_S
AC_PROG_MAKE_SET
AC_PROG_RANLIB


AUDIOSYSTEM_DEPLIBS=""

# Checks for libraries.
AC_MSG_CHECKING(for pthread)
AC_ARG_WITH(pthread,
  AS_HELP_STRING([--with-pthread], [Use pthread (default = yes)]),
  [ have_pthread="$withval" ], [ have_pthread="yes" ])
if test "$have_pthread" = "yes"; then
  AC_CHECK_LIB([pthread], [pthread_join], [HAVE_LIBPTHREAD="yes"])
  if test "$HAVE_LIBPTHREAD" = "yes"; then
    AUDIOSYSTEM_DEPLIBS="$AUDIOSYSTEM_DEPLIBS -lpthread"
    AC_DEFINE([HAVE_LIBPTHREAD], 1, [Have libpthread])
  fi
else
  AC_MSG_RESULT(no)
fi

AC_MSG_CHECKING(for tinyalsa)
AC_ARG_WITH(tinyalsa,
  AS_HELP_STRING([--with-tinyalsa], [Use tinyalsa (default = yes)]),
  [ have_tinyalsa="$withval" ], [ have_tinyalsa="yes" ])
if test "$have_tinyalsa" = "yes"; then
  AC_CHECK_LIB([tinyalsa], [pcm_open], [HAVE_LIBTINYALSA="yes"])
  if test "$HAVE_LIBTINYALSA" = "yes"; then
    AUDIOSYSTEM_DEPLIBS="$AUDIOSYSTEM_DEPLIBS -ltinyalsa"
    AC_DEFINE([HAVE_LIBTINYALSA], 1, [Have libtinyalsa])
  fi
else
  AC_MSG_RESULT(no)
fi

AC_MSG_CHECKING(for speexdsp)
AC_ARG_WITH(speexdsp,
  AS_HELP_STRING([--with-speexdsp], [Use speexdsp (default = yes)]),
  [ have_speexdsp="$withval" ], [ have_speexdsp="yes" ])
if test "$have_speexdsp" = "yes"; then
  AC_CHECK_LIB([speexdsp], [speex_resampler_init_frac], [HAVE_LIBSPEEXDSP="yes"])
  if test "$HAVE_LIBSPEEXDSP" = "yes"; then
    AUDIOSYSTEM_DEPLIBS="$AUDIOSYSTEM_DEPLIBS -lspeexdsp"
    AC_DEFINE([HAVE_LIBSPEEXDSP], 1, [Have libspeexdsp])
  fi
else
  AC_MSG_RESULT(no)
fi

AC_MSG_CHECKING(for json_c)
AC_ARG_WITH(json_c,
  AS_HELP_STRING([--with-json_c], [Use json_c (default = yes)]),
  [ have_json_c="$withval" ], [ have_json_c="yes" ])
if test "$have_json_c" = "yes"; then
  AC_CHECK_LIB([json-c], [json_object_object_get], [HAVE_LIBJSON_C="yes"])
  if test "$HAVE_LIBJSON_C" = "yes"; then
    AC_DEFINE([HAVE_LIBJSON_C], 1, [Have libjson-c])
  fi
else
  AC_MSG_RESULT(no)
fi

AC_SUBST(AUDIOSYSTEM_DEPLIBS)

# Checks for header files.
AC_CHECK_HEADERS([fcntl.h stdint.h stdlib.h string.h sys/time.h unistd.h])

# Checks for typedefs, structures, and compiler characteristics.
AC_CHECK_HEADER_STDBOOL
AC_C_INLINE
AC_TYPE_INT16_T
AC_TYPE_INT32_T
AC_TYPE_INT64_T
AC_TYPE_INT8_T
AC_TYPE_SIZE_T
AC_TYPE_SSIZE_T
AC_TYPE_UINT16_T
AC_TYPE_UINT32_T
AC_TYPE_UINT64_T
AC_TYPE_UINT8_T

AC_ARG_ENABLE(hw,
        [AC_HELP_STRING([--enable-hw],[enable audiosystem hw])],
        [ case "${enableval}" in
          yes) enable_hw=true ;;
          no)  enable_hw=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw) ;;
    esac],
    [enable_hw=false])

AC_ARG_ENABLE(hw-pcm,
        [AC_HELP_STRING([--enable-hw-pcm],[enable audiosystem hw pcm])],
        [ case "${enableval}" in
          yes) enable_hw_pcm=true ;;
          no)  enable_hw_pcm=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-pcm) ;;
    esac],
    [enable_hw_pcm=false])

AC_ARG_ENABLE(hw-multipcm,
        [AC_HELP_STRING([--enable-hw-multipcm],[enable audiosystem hw multi pcm])],
        [ case "${enableval}" in
          yes) enable_hw_multipcm=true ;;
          no)  enable_hw_multipcm=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-multipcm) ;;
    esac],
    [enable_hw_multipcm=false])

AC_ARG_ENABLE(hw-amp,
        [AC_HELP_STRING([--enable-hw-amp],[enable audiosystem hw amp])],
        [ case "${enableval}" in
          yes) enable_hw_amp=true ;;
          no)  enable_hw_amp=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-amp) ;;
    esac],
    [enable_hw_amp=false])

AC_ARG_ENABLE(hw-bt,
        [AC_HELP_STRING([--enable-hw-bt],[enable audiosystem hw bluetooth])],
        [ case "${enableval}" in
          yes) enable_hw_bt=true ;;
          no)  enable_hw_bt=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-bt) ;;
    esac],
    [enable_hw_bt=false])

AC_ARG_ENABLE(hw-usb,
        [AC_HELP_STRING([--enable-hw-usb],[enable audiosystem hw usb])],
        [ case "${enableval}" in
          yes) enable_hw_usb=true ;;
          no)  enable_hw_usb=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-usb) ;;
    esac],
    [enable_hw_usb=false])

AC_ARG_ENABLE(hw-eq,
        [AC_HELP_STRING([--enable-hw-eq],[enable audiosystem hw eq])],
        [ case "${enableval}" in
          yes) enable_hw_eq=true ;;
          no)  enable_hw_eq=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-eq) ;;
    esac],
    [enable_hw_eq=false])

AC_ARG_ENABLE(hw-sweq,
        [AC_HELP_STRING([--enable-hw-sweq],[enable audiosystem hw sweq])],
        [ case "${enableval}" in
          yes) enable_hw_sweq=true ;;
          no)  enable_hw_sweq=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-sweq) ;;
    esac],
    [enable_hw_sweq=false])

AC_ARG_ENABLE(hw-drc,
        [AC_HELP_STRING([--enable-hw-drc],[enable audiosystem hw drc])],
        [ case "${enableval}" in
          yes) enable_hw_drc=true ;;
          no)  enable_hw_drc=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-hw-drc) ;;
    esac],
    [enable_hw_drc=false])

AC_ARG_ENABLE(as-track,
        [AC_HELP_STRING([--enable-as-track],[enable audiosystem track])],
        [ case "${enableval}" in
          yes) enable_as_track=true ;;
          no)  enable_as_track=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-as-track) ;;
    esac],
    [enable_as_track=false])

AC_ARG_ENABLE(as-record,
        [AC_HELP_STRING([--enable-as-record],[enable audiosystem record])],
        [ case "${enableval}" in
          yes) enable_as_record=true ;;
          no)  enable_as_record=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-as-record) ;;
    esac],
    [enable_as_record=false])

AC_ARG_ENABLE(utils,
        [AC_HELP_STRING([--enable-utils],[enable audiosystem hw utils])],
        [ case "${enableval}" in
          yes) enable_utils=true ;;
          no)  enable_utils=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-utils) ;;
    esac],
    [enable_utils=false])

AC_ARG_ENABLE(utils-loop,
        [AC_HELP_STRING([--enable-utils-loop],[enable audiosystem hw utils loop])],
        [ case "${enableval}" in
          yes) enable_utils_loop=true ;;
          no)  enable_utils_loop=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-utils-loop) ;;
    esac],
    [enable_utils_loop=false])

AC_ARG_ENABLE(plugin,
        [AC_HELP_STRING([--enable-plugin],[enable audiosystem plugin])],
        [ case "${enableval}" in
          yes) enable_plugin=true ;;
          no)  enable_plugin=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin) ;;
    esac],
    [enable_plugin=false])

AC_ARG_ENABLE(plugin-bitconvert,
        [AC_HELP_STRING([--enable-plugin-bitconvert],[enable audiosystem plugin bitconvert])],
        [ case "${enableval}" in
          yes) enable_plugin_bitconvert=true ;;
          no)  enable_plugin_bitconvert=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin-bitconvert) ;;
    esac],
    [enable_plugin_bitconvert=false])

AC_ARG_ENABLE(plugin-channelmap,
        [AC_HELP_STRING([--enable-plugin-channelmap],[enable audiosystem plugin channelmap])],
        [ case "${enableval}" in
          yes) enable_plugin_channelmap=true ;;
          no)  enable_plugin_channelmap=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin-channelmap) ;;
    esac],
    [enable_plugin_channelmap=false])

AC_ARG_ENABLE(plugin-rate,
        [AC_HELP_STRING([--enable-plugin-rate],[enable audiosystem plugin rate])],
        [ case "${enableval}" in
          yes) enable_plugin_rate=true ;;
          no)  enable_plugin_rate=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin-rate) ;;
    esac],
    [enable_plugin_rate=false])

AC_ARG_ENABLE(plugin-softvol,
        [AC_HELP_STRING([--enable-plugin-softvol],[enable audiosystem plugin softvol])],
        [ case "${enableval}" in
          yes) enable_plugin_softvol=true ;;
          no)  enable_plugin_softvol=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin-softvol) ;;
    esac],
    [enable_plugin_softvol=false])

AC_ARG_ENABLE(plugin-adjust,
        [AC_HELP_STRING([--enable-plugin-adjust],[enable audiosystem plugin adjust])],
        [ case "${enableval}" in
          yes) enable_plugin_adjust=true ;;
          no)  enable_plugin_adjust=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin-adjust) ;;
    esac],
    [enable_plugin_adjust=false])

AC_ARG_ENABLE(plugin-mixerctl,
        [AC_HELP_STRING([--enable-plugin-mixerctl],[enable audiosystem plugin mixerctl])],
        [ case "${enableval}" in
          yes) enable_plugin_mixerctl=true ;;
          no)  enable_plugin_mixerctl=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-plugin-mixerctl) ;;
    esac],
    [enable_plugin_mixerctl=false])

AC_ARG_ENABLE(parse-params,
        [AC_HELP_STRING([--enable-parse-params],[enable audiosystem parse params])],
        [ case "${enableval}" in
          yes) enable_parse_params=true ;;
          no)  enable_parse_params=false ;;
          *)   AC_MSG_ERROR(bad value ${enableval} for --enable-parse-params) ;;
    esac],
    [enable_parse_params=false])

AM_CONDITIONAL([ENABLE_HW], [test x$enable_hw = xtrue])
AM_CONDITIONAL([ENABLE_HW_PCM], [test x$enable_hw_pcm = xtrue])
AM_CONDITIONAL([ENABLE_HW_MULTIPCM], [test x$enable_hw_multipcm = xtrue])
AM_CONDITIONAL([ENABLE_HW_AMP], [test x$enable_hw_amp = xtrue])
AM_CONDITIONAL([ENABLE_HW_BT], [test x$enable_hw_bt = xtrue])
AM_CONDITIONAL([ENABLE_HW_USB], [test x$enable_hw_usb = xtrue])
AM_CONDITIONAL([ENABLE_HW_EQ], [test x$enable_hw_eq = xtrue])
AM_CONDITIONAL([ENABLE_HW_SWEQ], [test x$enable_hw_sweq = xtrue])
AM_CONDITIONAL([ENABLE_HW_DRC], [test x$enable_hw_drc = xtrue])
AM_CONDITIONAL([ENABLE_AS_TRACK], [test x$enable_as_track = xtrue])
AM_CONDITIONAL([ENABLE_AS_RECORD], [test x$enable_as_record = xtrue])
AM_CONDITIONAL([ENABLE_UTILS], [test x$enable_utils = xtrue])
AM_CONDITIONAL([ENABLE_UTILS_LOOP], [test x$enable_utils_loop = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN], [test x$enable_plugin = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN_BITCONVERT], [test x$enable_plugin_bitconvert = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN_CHANNELMAP], [test x$enable_plugin_channelmap = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN_RATE], [test x$enable_plugin_rate = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN_SOFTVOL], [test x$enable_plugin_softvol = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN_ADJUST], [test x$enable_plugin_adjust = xtrue])
AM_CONDITIONAL([ENABLE_PLUGIN_MIXERCTL], [test x$enable_plugin_mixerctl = xtrue])
AM_CONDITIONAL([ENABLE_PARSE_PARAMS], [test x$enable_parse_params = xtrue])

if test "$enable_hw_pcm" = "true"; then
  AC_DEFINE([ENABLE_HW_PCM], "1", [Define to 1 if hw pcm enabled])
fi

if test "$enable_hw_multipcm" = "true"; then
  AC_DEFINE([ENABLE_HW_MULTIPCM], "1", [Define to 1 if hw multi pcm enabled])
fi

if test "$enable_hw_amp" = "true"; then
  AC_DEFINE([ENABLE_HW_AMP], "1", [Define to 1 if hw amp enabled])
fi

if test "$enable_hw_bt" = "true"; then
  AC_DEFINE([ENABLE_HW_BT], "1", [Define to 1 if hw bt enabled])
fi

if test "$enable_hw_usb" = "true"; then
  AC_DEFINE([ENABLE_HW_USB], "1", [Define to 1 if hw usb enabled])
fi

if test "$enable_hw_eq" = "true"; then
  AC_DEFINE([ENABLE_HW_EQ], "1", [Define to 1 if hw eq enabled])
fi

if test "$enable_hw_sweq" = "true"; then
  AC_DEFINE([ENABLE_HW_SWEQ], "1", [Define to 1 if hw sweq enabled])
fi

if test "$enable_hw_drc" = "true"; then
  AC_DEFINE([ENABLE_HW_DRC], "1", [Define to 1 if hw drc enabled])
fi

if test "$enable_plugin_bitconvert" = "true"; then
  AC_DEFINE([ENABLE_PLUGIN_BITCONVERT], "1", [Define to 1 if bitconvert enabled])
fi

if test "$enable_plugin_channelmap" = "true"; then
  AC_DEFINE([ENABLE_PLUGIN_CHANNELMAP], "1", [Define to 1 if channelmap enabled])
fi

if test "$enable_plugin_rate" = "true"; then
  AC_DEFINE([ENABLE_PLUGIN_RATE], "1", [Define to 1 if rate enabled])
fi

if test "$enable_plugin_softvol" = "true"; then
  AC_DEFINE([ENABLE_PLUGIN_SOFTVOL], "1", [Define to 1 if softvol enabled])
fi

if test "$enable_plugin_adjust" = "true"; then
  AC_DEFINE([ENABLE_PLUGIN_ADJUST], "1", [Define to 1 if adjust enabled])
fi

if test "$enable_plugin_mixerctl" = "true"; then
  AC_DEFINE([ENABLE_PLUGIN_MIXERCTL], "1", [Define to 1 if mixer control enabled])
fi

if test "$enable_parse_params" = "true"; then
  AC_DEFINE([ENABLE_PARSE_PARAMS], "1", [Define to 1 if parse params enabled])
fi

# Checks for library functions.
AC_FUNC_MALLOC
AC_CHECK_FUNCS([gettimeofday memset pow strerror strstr strtoul])

AC_CONFIG_FILES([Makefile
                 src/Makefile
                 src/lib/Makefile
                 src/lib/audio_hw/Makefile
                 src/lib/audio_plugin/Makefile
                 src/utils/Makefile
                 src/utils/loop/Makefile
                 src/utils/test/Makefile])
AC_OUTPUT
