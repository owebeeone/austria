#
# 
#


IN_CXX_EXECUTABLE = $(MXS_BUILDPREFIX)apache_tool

IN_LDFLAGS = -lpthread -rdynamic -lrt

IN_LINKOBJS = $(MXI_ROOT)/src/cmd_optns/code/$(MXS_BUILDPREFIX)libcmdoptns.a \
              $(MXI_ROOT)/src/austria/code/$(MXS_BUILDPREFIX)libaustria.a \
			  $(MXI_ROOT)/src/libxml2/code/$(MXS_BUILDPREFIX)install/lib/libxml2.a
						
include Makefile.xsi


inst_tool :
	cp $(IN_CXX_EXECUTABLE) /var/www/
