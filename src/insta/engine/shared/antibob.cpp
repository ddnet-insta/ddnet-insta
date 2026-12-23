#include <base/detect.h>
#include <base/log.h>

#include <insta/engine/shared/antibob.h>

#ifdef CONF_PLATFORM_LINUX
#include <dlfcn.h>
#endif

#define LOOKUP_SYM(name) \
	m_pfn##name = (F##name)dlsym(RTLD_DEFAULT, "Antibob" #name); \
	if(!m_pfn##name) \
		log_error("antibot", "symbol 'Antibob" #name "' not found");

void CEngineAntibobAbi::OnInit()
{
#ifndef CONF_PLATFORM_LINUX
	log_warn("antibot", "antibob extensions not supported on this platform");
#else
	LOOKUP_SYM(ModuleAbiVersion);

	if(ModuleAbiVersion() != ANTIBOB_ABI_VERSION)
	{
		log_error(
			"antibot/server",
			"antibob abi version mismatch server=%d antibot_module=%d",
			ANTIBOB_ABI_VERSION,
			ModuleAbiVersion());
		return;
	}

	LOOKUP_SYM(OnUdpRecv);

#endif
}

#undef LOOKUP_SYM

int CEngineAntibobAbi::ModuleAbiVersion()
{
	if(!m_pfnModuleAbiVersion)
		return 0;
	return m_pfnModuleAbiVersion();
}

bool CEngineAntibobAbi::OnUdpRecv(int ClientId, bool IsSixup, const unsigned char *pData, size_t DataSize)
{
	if(!m_pfnOnUdpRecv)
		return false;
	return m_pfnOnUdpRecv(ClientId, IsSixup, pData, DataSize);
}
