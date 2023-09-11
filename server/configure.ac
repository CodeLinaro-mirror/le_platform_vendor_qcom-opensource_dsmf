AC_PREREQ(2.61)
AC_INIT([dsmd], [1.0.0])
AM_INIT_AUTOMAKE([-Wall gnu foreign subdir-objects])
AC_CONFIG_SRCDIR([Makefile.am])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIRS([m4])


AM_PROG_AR
AC_PROG_CC
AC_PROG_CXX
AC_PROG_INSTALL
PKG_PROG_PKG_CONFIG

LT_INIT([disable-static])

AC_ARG_WITH([glib],
      AS_HELP_STRING([--with-glib],
               [enable glib, building HLOS systems which use glib]))

if (test "x${with_glib}" = "xyes"); then
    AC_DEFINE(ENABLE_USEGLIB, 1, [Define if HLOS systems uses glib])
    PKG_CHECK_MODULES(GTHREAD, gthread-2.0 >= 2.16, dummy=yes,
                            AC_MSG_ERROR(GThread >= 2.16 is required))
    PKG_CHECK_MODULES(GLIB, glib-2.0 >= 2.16, dummy=yes,
                            AC_MSG_ERROR(GLib >= 2.16 is required))
    GLIB_CFLAGS="$GLIB_CFLAGS $GTHREAD_CFLAGS"
    GLIB_LIBS="$GLIB_LIBS $GTHREAD_LIBS"
    AC_SUBST(GLIB_CFLAGS)
    AC_SUBST(GLIB_LIBS)
fi

AM_CONDITIONAL(USE_GLIB, test "x${with_glib}" = "xyes")

AC_ARG_WITH(systemd,
    AS_HELP_STRING([--with-systemd], [enable logd based logging in systemd]),
    [SYSTEMD="yes"],
    [SYSTEMD="no"])

AM_CONDITIONAL([USE_SYSTEMD], [test "x${SYSTEMD}" != "xno"])

AC_CONFIG_FILES([ \
        Makefile  \
        libdsmclient.pc \
        ])
AC_OUTPUT
