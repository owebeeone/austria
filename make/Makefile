
# Application specific Makefile for $(MXI_ROOT)/make
#
# Some potential race conditions exist here for distclean etc
#

ifeq ($(MXI_ROOT),)
MXI_ROOT:=$(shell foo="`pwd`"; export foo; while [ "$$foo" \!= "/" -a \! -f "$$foo/make/MakeXS.m4" ]; do foo=`(cd "$$foo/.."; /bin/pwd)`; done ; echo $$foo)
ifeq ($(MXI_ROOT),/)
$(error MXI_ROOT is not defined or cannot be found)
endif
endif

IN_TARGETS_SETUP=MakeXS
IN_FILES_CLEAN=MakeXS

include MakeXS

all:

MakeXS : MakeXS.m4 MakeXSConf.m4
	m4 MakeXS.m4 > MakeXS
	MXI_ROOT="$(MXI_ROOT)"; export MXI_ROOT; $(MAKE) -f MakeXS make_Includedirs

