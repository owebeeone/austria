#
# 
#

TARGETS=../../qli_tool/win32/projects/qlitool/release.winx64/qlitool.exe \
 ../../qli_explorer/win32/projects/x64/Release/qli_explorer.dll \
 ../../csq_explorer/win32/projects/csq_explorer/x64/Release/csq_explorer.dll

TARGET_PDB=$(patsubst %.exe, %.pdb, $(patsubst %.dll, %.pdb, $(TARGETS)))

OTHER_FILES=LICENSE.TXT README.TXT qli_icon.ico \
	redist/x64/Microsoft.VC141.CRT/concrt140.dll \
	redist/x64/Microsoft.VC141.CRT/msvcp140.dll \
	redist/x64/Microsoft.VC141.CRT/vccorlib140.dll \
	redist/x64/Microsoft.VC141.CRT/vcruntime140.dll \
	redist/x64/Microsoft.VC141.CXXAMP/vcamp140.dll

COMPIL32=compil32

include Makefile.xsi

.PHONY: create_installer
create_installer: $(MXS_BUILDDIR)
	tar xzvf redist.tgz
	cd ../../qli_tool/win32/projects/qlitool && cmd /c build.bat
	cd ../../qli_explorer/win32/projects/qli_explorer && cmd /c build.bat
	cd ../../csq_explorer/win32/projects/csq_explorer && cmd /c build.bat
	mkdir -p $(MXS_BUILDDIR)/install_files
	cp $(TARGETS) $(MXS_BUILDDIR)/install_files
	mkdir -p $(MXS_BUILDDIR)/debug_files
	cp $(TARGET_PDB) $(MXS_BUILDDIR)/debug_files
	cp $(OTHER_FILES) $(MXS_BUILDDIR)/install_files
	cp qli_explorer_script.iss $(MXS_BUILDDIR)
	$(COMPIL32) /cc $(MXS_BUILDDIR)/qli_explorer_script.iss



