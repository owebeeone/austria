#
#
#
 
#ftp://gborg.postgresql.org/pub/libpqxx/stable/libpqxx-2.5.0.tar.gz


PACKAGEBUILD_CMD=( false )

PACKAGEBUILD_INSTALL=( false )

PACKAGECONFIGURE=( \
	touch $$PACKAGE_ROOT/$(MXS_EX_MODULE_NAME)/mxs_excl_incl ; \
	false \
)

IN_PREBUILD_SUFFIX=common-$(MXI_ARCH)

IN_EX_VERS_STR=2.5.5
IN_EX_RELEASE_TYPE=
IN_EX_PACKAGE_NAME=libpqxx
IN_EX_EXTRACT_METHOD=TGZ
IN_EX_URL_SRC=ftp://gborg.postgresql.org/pub/libpqxx/stable/
IN_TARGETS_ALL=external_all
 
include Makefile.xsi

