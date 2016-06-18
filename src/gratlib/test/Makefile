#
# 
#

IN_CXX_EXECUTABLE = $(MXS_BUILDPREFIX)tst_main

IN_RM_JUNK=

IN_TEST_COMMAND = if $(IN_CXX_EXECUTABLE) --assert_aborts; then rm -f $(IN_RM_JUNK); true; else rm -f $(IN_RM_JUNK); false; fi

IN_LINKOBJS = \
	../../dxflib/code/$(MXS_BUILDPREFIX)libdxf.a \
	../../austria/code/$(MXS_BUILDPREFIX)libaustria.a \
#end macro


IN_LIBS = z m dl
#IN_LIBS = z m dl efence #uncomment this to get efence

#IN_LDFLAGS = -static

test: build_test

.PHONY: build_test
IN_BASE_TARGET_ALL=build_test

include Makefile.xsi
