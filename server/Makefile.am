ACLOCAL_AMFLAGS = -I m4

bin_PROGRAMS = dsmd

dsmd_SOURCES  = source/DSMDaemon.cpp
dsmd_SOURCES += source/DeviceState.cpp
dsmd_SOURCES += source/DeviceStateTransition.cpp
dsmd_SOURCES += source/DeviceStateManager.cpp

dsmd_CPPFLAGS  = -std=c++17
dsmd_CPPFLAGS += -I$(top_srcdir)/include
dsmd_CPPFLAGS += -DUSE_GLIB -include glib.h -Dstrlcpy=g_strlcpy @GLIB_CFLAGS@
dsmd_LDFLAGS = -ljsoncpp -lpthread
dsmd_LDFLAGS += @GLIB_LIBS@

#DSMClient lib that clients can link against.
lib_LTLIBRARIES = libdsmclient.la

libdsmclient_la_SOURCES = source/DSMClientlib.c
libdsmclient_la_CFLAGS  = -I$(top_srcdir)/include
libdsmclient_la_CFLAGS += -DUSE_GLIB -include glib.h -Dstrlcpy=g_strlcpy @GLIB_CFLAGS@
libdsmclient_la_LIBADD  = -lpthread
libdsmclient_la_LDFLAGS = -shared -no-version @GLIB_LIBS@

# Export headers and pkgconfig
dsmf_includedir       = $(includedir)/dsmf
dsmf_include_HEADERS  = include/DSMClient.h
dsmf_include_HEADERS += include/DSMEnums.h

pkgconfigdir   = $(libdir)/pkgconfig
pkgconfig_DATA = libdsmclient.pc
EXTRA_DIST     = $(pkgconfig_DATA)

# Export configuration JSON files to /etc/dsmf/configs
dsmf_confdir = ${sysconfdir}/dsmf/configs

dsmf_conf_DATA  = configs/aurora-xr/states.json
dsmf_conf_DATA += configs/aurora-xr/transitions.json

# Install systemd service
if USE_SYSTEMD
root_libdir = "/lib"
dsmd_systemddir = $(root_libdir)/systemd/system
dsmd_systemd_DATA  = dsmd.service
endif
