ACLOCAL_AMFLAGS = -I m4

bin_PROGRAMS  = dsmc

dsmc_SOURCES  = Main.cpp

dsmc_CPPFLAGS = @DSMF_CFLAGS@
dsmc_CPPFLAGS += -DUSE_GLIB -include glib.h -Dstrlcat=g_strlcat @GLIB_CFLAGS@

dsmc_LDFLAGS  = @DSMF_LIBS@ @GLIB_LIBS@
