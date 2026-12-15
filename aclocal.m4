#
# Include the TEA standard macro set
#

builtin(include,tclconfig/tcl.m4)

#
# Add here whatever m4 macros you want to define for your package
#
AC_SUBST(MACHINE)

dnl MY_CHECK_DLADDR
dnl   Determines whether dladdr() is usable and how to get it.
dnl   Defines:  HAVE_DLADDR, HAVE_DL_INFO_DLI_FNAME (config.h)
dnl             plus whichever feature macro was needed (e.g. _GNU_SOURCE)
dnl   Substs:   DLADDR_LIBS (e.g. "-ldl" or empty)
AC_DEFUN([MY_CHECK_DLADDR], [
  AC_CHECK_HEADERS([dlfcn.h])

  AC_CACHE_CHECK([for dladdr and required defines/libraries],
    [my_cv_dladdr_config], [
    my_cv_dladdr_config=no
    my_save_CPPFLAGS=$CPPFLAGS
    my_save_LIBS=$LIBS
    for my_def in none _GNU_SOURCE __EXTENSIONS__ _DARWIN_C_SOURCE _BSD_SOURCE; do
      for my_lib in none -ldl; do
        CPPFLAGS=$my_save_CPPFLAGS
        LIBS=$my_save_LIBS
        test "x$my_def" != xnone && CPPFLAGS="$CPPFLAGS -D$my_def"
        test "x$my_lib" != xnone && LIBS="$my_lib $LIBS"
        AC_LINK_IFELSE([AC_LANG_PROGRAM([[
#include <dlfcn.h>
]], [[
Dl_info info;
return dladdr((const void *)&main, &info) == 0;
]])], [my_cv_dladdr_config="$my_def:$my_lib"])
        test "x$my_cv_dladdr_config" != xno && break
      done
      test "x$my_cv_dladdr_config" != xno && break
    done
    CPPFLAGS=$my_save_CPPFLAGS
    LIBS=$my_save_LIBS
  ])

  DLADDR_LIBS=
  if test "x$my_cv_dladdr_config" != xno; then
    my_def=${my_cv_dladdr_config%%:*}
    my_lib=${my_cv_dladdr_config#*:}

    AC_DEFINE([HAVE_DLADDR], [1], [Define if dladdr() is available])

    if test "x$my_def" != xnone; then
      AC_DEFINE_UNQUOTED([$my_def], [1],
        [Feature macro required to expose dladdr() in <dlfcn.h>])
    fi
    if test "x$my_lib" != xnone; then
      DLADDR_LIBS=$my_lib
    fi

    dnl AC_DEFINE above adds the feature macro to confdefs.h, so this
    dnl check sees the same environment the real code will.
    AC_CHECK_MEMBERS([Dl_info.dli_fname], [], [], [[#include <dlfcn.h>]])
  fi
  AC_SUBST([DLADDR_LIBS])
])
