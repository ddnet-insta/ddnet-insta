#ifndef INSTA_ENGINE_SHARED_ANTIBOB_H
#define INSTA_ENGINE_SHARED_ANTIBOB_H

#include <cstddef>

#define ANTIBOB_ABI_VERSION 1200

// custom antibob antibot api
// the antibob module has to support it
// you can not depend on this abi being available
// only antibob based antibot modules support it, not the vanilla ddnet spec
class CEngineAntibobAbi
{
public:
	typedef int (*FModuleAbiVersion)();
	typedef bool (*FOnUdpRecv)(int CliemtId, bool IsSixup, const unsigned char *pData, size_t DataSize);

	void OnInit();

	// returns 0 if the antibot module does not
	// support the antibob version abi
	int ModuleAbiVersion();

	// return true to drop the incoming udp packet
	bool OnUdpRecv(int ClientId, bool IsSixup, const unsigned char *pData, size_t DataSize);

private:
	FModuleAbiVersion m_pfnModuleAbiVersion = nullptr;
	FOnUdpRecv m_pfnOnUdpRecv = nullptr;
};

#endif
