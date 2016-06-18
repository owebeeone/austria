# For information on SQLite go to: http://www.sqlite.org/

IN_EX_VERS_STR=3.2.2
IN_EX_PACKAGE_NAME=sqlite
IN_EX_EXTRACT_METHOD=TGZ
IN_EX_URL_SRC=http://www.sqlite.org/
IN_TARGETS_ALL=external_all

PACKAGECONFIGURE=\
	INSTALLDIR=$$PACKAGE_ROOT/install; \
	PATCH_DIR=$$PACKAGE_ROOT/../patch; \
	./configure --prefix=$$INSTALLDIR; \
	rm $$PATCH_DIR/patchfile; \
	cp -r $$PACKAGE_ROOT/$(MXS_EX_MODULE_NAME)/ $$PACKAGE_ROOT/temp/; \
	cp $$PATCH_DIR/os_unix.c $$PACKAGE_ROOT/temp/src/; \
	cp $$PATCH_DIR/os_win.c $$PACKAGE_ROOT/temp/src/; \
	cp $$PATCH_DIR/os_win.h $$PACKAGE_ROOT/temp/src/; \
	cp $$PATCH_DIR/shell.c $$PACKAGE_ROOT/temp/src/; \
	cp $$PATCH_DIR/printf.test $$PACKAGE_ROOT/temp/test/; \
	diff -r -u $$PACKAGE_ROOT/$(MXS_EX_MODULE_NAME)/ $$PACKAGE_ROOT/temp/ > $$PATCH_DIR/patchfile; \
	rm -rf $$PACKAGE_ROOT/temp/; \
	patch -p0 < $$PATCH_DIR/patchfile; \
        cp $$PATCH_DIR/Makefile.gx86 $$PACKAGE_ROOT/$(MXS_EX_MODULE_NAME)/Makefile

PACKAGEBUILD_CMD=\
	$(MAKE) -j 2 || exit 1; \
        exit 0
# Disable the tests for now. Will need to come back to these later.
#	$(MAKE) test || exit 1; \
#	exit 0

# The Sqlite Makefile installer is broken. It tries to install
# its TCL components in /usr even if you tell it not to! We have
# to work around this in the following...
PACKAGEBUILD_INSTALL=\
        grep -v tclinstaller Makefile > Makefile.new; \
        mv Makefile.new Makefile; \
	$(MAKE) install

include Makefile.xsi
