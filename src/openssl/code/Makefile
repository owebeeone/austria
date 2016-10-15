# For information on OpenSSL go to: http://www.openssl.org/

IN_EX_VERS_STR=1.1.0b
IN_EX_PACKAGE_NAME=openssl
IN_EX_EXTRACT_METHOD=TGZ
IN_EX_URL_SRC=ftp://ftp.openssl.org/source/
IN_TARGETS_ALL=external_all

# IN_EX_CONFIG_OPTIONS defined in Makefile.<arch>.defs

PACKAGECONFIGURE=\
	INSTALLDIR=$$PACKAGE_ROOT/install; \
	./Configure --prefix=$$INSTALLDIR --openssldir=$$INSTALLDIR/openssl $(IN_EX_CONFIG_OPTIONS) && \
		touch mxs_excl_incl

PACKAGEBUILD_CMD=\
	$(MAKE) || exit 1; \
	$(MAKE) test || exit 1; \
	exit 0

PACKAGEBUILD_INSTALL=\
	$(MAKE) install; \
	INCDIR=$$PACKAGE_ROOT/install/include; \
	echo "file place holder for auto creation of include path" > $$INCDIR/__place_holder__.h; \
	touch $$INCDIR/openssl/mxs_excl_incl

include Makefile.xsi
