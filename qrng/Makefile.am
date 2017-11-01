qrngdir           = $(prefix)/qrng

qrng_PROGRAMS     = qrngtest

qrngtest_SOURCES = qrngtest.c

qrngtest_LDFLAGS = -lrt -lpthread

if USE_GLIB
    qrngtest_CPPFLAGS  = $(AM_CFLAGS) -DUSE_GLIB -Dstrlcpy=g_strlcpy @GLIB_CFLAGS@
    qrngtest_LDFLAGS  += @GLIB_LIBS@
endif

dist_qrng_SCRIPTS = qrngtest.sh run.sh

dist_qrng_DATA    = README.txt
