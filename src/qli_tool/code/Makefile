#
# Makefile based on MakeXS.
#

IN_CXX_EXECUTABLE = $(MXS_BUILDPREFIX)qli_tool
IN_LIBS = rt z m cmdoptns qli_tool_util qli_utils fmt qli_parser csq_utils austria boost_filesystem boost_system


IN_LINKOBJS = $(MXI_ROOT)/src/cmd_optns/code/$(MXS_BUILDPREFIX)libcmdoptns.a \
              $(MXI_ROOT)/src/austria/code/$(MXS_BUILDPREFIX)libaustria.a \
              $(MXI_ROOT)/src/libxml2/code/$(MXS_BUILDPREFIX)install/lib/libxml2.a \

include Makefile.xsi

