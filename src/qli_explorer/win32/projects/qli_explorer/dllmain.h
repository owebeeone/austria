// dllmain.h : Declaration of module class.

class Cqli_explorerModule : public ATL::CAtlDllModuleT< Cqli_explorerModule >
{
public :
	DECLARE_LIBID(LIBID_qli_explorerLib)
	DECLARE_REGISTRY_APPID_RESOURCEID(IDR_QLI_EXPLORER, "{EE490C6F-F476-4C96-9BE3-FFF04D1FDC9A}")
};

extern class Cqli_explorerModule _AtlModule;
