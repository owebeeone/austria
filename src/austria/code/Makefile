#
# 
#

IN_STATIC_LIBRARY = libaustria

include Makefile.xsi

$(MXS_BUILDPREFIX)/at_http_lexer.o : at_http_response.h at_http_request.h


ALEX_GEN_FILES=at_http_response.h at_http_request.h

#
# the rule to build at_http_response.h at_http_request.h depends on alex
# so we only enable it if it is needed.
#
NOT_HAVE_BOTH_H_FILES=$(if $(wildcard at_http_response.h),$(if $(wildcard at_http_request.h),,1),1)

ifeq ($(NOT_HAVE_BOTH_H_FILES),1)

at_http_%.h : at_http_%.aa at_http_base.aa
	alex -s$@ -nat_http -p/dev/null $<

endif

.PHONY: regen_alex
regen_alex :
	rm -f $(ALEX_GEN_FILES)
	$(MAKE) $(ALEX_GEN_FILES)
