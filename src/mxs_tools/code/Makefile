#
# Makefile based on MakeXS.
#

IN_USE_CYGWIN_GCC = 1
IN_CXX_EXECUTABLE = $(MXS_BUILDPREFIX)mxs_tools

IN_LINKOBJS = $(MXI_ROOT)/src/cmd_optns/code/$(MXS_BUILDPREFIX)libcmdoptns.a \
              $(MXI_ROOT)/src/austria/code/$(MXS_BUILDPREFIX)libaustria.a \
              $(MXI_ROOT)/src/libxml2/code/$(MXS_BUILDPREFIX)install/lib/libxml2.a

IN_LIBS = rt z m

include Makefile.xsi

install_tool : $(IN_CXX_EXECUTABLE)
	mkdir -p $(MXI_ROOT)/make/$(MXI_ARCH)
	cp $(IN_CXX_EXECUTABLE) $(MXI_ROOT)/make/$(MXI_ARCH)/mxs_tools
