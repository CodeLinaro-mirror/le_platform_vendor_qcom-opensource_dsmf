AC_PREREQ(2.61)
AC_INIT([dsmc], [1.0.0])
AM_INIT_AUTOMAKE([-Wall gnu foreign subdir-objects])
AC_CONFIG_SRCDIR([Makefile.am])
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIRS([m4])


AM_PROG_AR
AC_PROG_CC
AC_PROG_CXX
AC_PROG_INSTALL

LT_INIT([disable-static])

PKG_CHECK_MODULES([DSMF], [libdsmclient])
AC_SUBST([DSMF_CFLAGS])
AC_SUBST([DSMF_LIBS])

AC_CONFIG_FILES([ \
        Makefile  \
        ])
AC_OUTPUT
