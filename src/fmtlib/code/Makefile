#
# 
#

#https://github.com/fmtlib/fmt/archive/3.0.1.tar.gz

IN_EX_VERS_STR=3.0.1
IN_EX_RELEASE_TYPE=
IN_EX_PACKAGE_NAME=fmt
IN_EX_EXTRACT_METHOD=TGZ
IN_EX_URL_SRC=https://github.com/fmtlib/fmt/archive/
IN_EX_DISTRO_NAME=$(MXS_EX_VERS_STR)$(MXS_EX_RELEASE_TYPE)

#IN_TARGETS_ALL=external_all

IN_CPP_EXTENSION=.cc
IN_CXXFILES=$(wildcard fmt/*.cc)

IN_STATIC_LIBRARY=libfmt

ifeq ($(wildcard $(MXS_BUILDDIR)/fmt),)
MXS_OBJDIR_DEP=$(MXS_BUILDDIR)/fmt
else
MXS_OBJDIR_DEP=
endif

include Makefile.xsi
