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

AC_CONFIG_FILES([ \
        Makefile  \
        libdsmclient.pc \
        ])
AC_OUTPUT
