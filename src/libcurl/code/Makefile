# Mirrors in California:
# http://curl.tolix.org/download/
# http://curl.webhosting76.com/download/
# http://curl.signal42.com/download/
# http://www.mirrormonster.com/curl/download/

IN_EX_VERS_STR=7.15.1
IN_EX_PACKAGE_NAME=curl
IN_EX_EXTRACT_METHOD=TGZ
IN_EX_URL_SRC=http://curl.haxx.se/download/
IN_TARGETS_ALL=external_all
IN_SKIP_INCLUDE_DIR_BUILD=1

# Remove the ifdef below, as well as file patch-for-debugging, once the G-bug is fixed
ifdef GUIDO_DEBUG
IN_EX_TGZ_EXTRACT_CMD=tar xzf ../$^; patch -p0 < ../patch-for-debugging
endif

include Makefile.xsi
