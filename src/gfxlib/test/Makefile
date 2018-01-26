#
# 
#

IN_CXX_EXECUTABLE = $(MXS_BUILDPREFIX)tst_main

IN_RM_JUNK=Test.Text TestGL.txt test.fp* testasync.* rwfile.txt multiwrite.test

IN_TEST_COMMAND = if $(IN_CXX_EXECUTABLE) --assert_aborts; then rm -f $(IN_RM_JUNK); true; else rm -f $(IN_RM_JUNK); false; fi

IN_LINKOBJS = \
	../../austria/code/$(MXS_BUILDPREFIX)/libaustria.a \
	../../libxml2/code/$(MXS_BUILDPREFIX)install/lib/libxml2.a \
	../../openssl/code/$(MXS_BUILDPREFIX)install/lib/libcrypto.a

IN_LIBS = z m dl

#IN_LDFLAGS = -static

test: build_test

.PHONY: build_test
IN_BASE_TARGET_ALL=build_test

include Makefile.xsi
