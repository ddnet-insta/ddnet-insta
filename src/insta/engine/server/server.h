#ifndef INSTA_ENGINE_SERVER_SERVER_H
#define INSTA_ENGINE_SERVER_SERVER_H
#undef INSTA_ENGINE_SERVER_SERVER_H
// hack for headerguard linter
#endif

#ifndef IN_CLASS_ENGINE_SERVER_SERVER

#include <insta/engine/shared/antibob.h>
#include <insta/engine/shared/ssh_server.h>
#include <insta/server/antibob.h>

class CServer : public IServer
{
#endif // IN_CLASS_ENGINE_SERVER_SERVER
public:
	std::vector<std::string> m_vMapPool;
	void AddMapToRandomPool(const char *pMap) override;
	void ClearRandomMapPool() override;
	const char *GetRandomMapFromPool() override;
	void ShutdownServer() override { m_RunServer = STOPPING; }
	CAuthManager *AuthManager() override { return &m_AuthManager; }
	static void ConRedirect(IConsole::IResult *pResult, void *pUser);
	bool SixupUsernameAuth(int ClientId, const char *pCredentials) override;
	int CreateTee(const char *pName) override;
	void DropTee(int ClientId) override;
	bool IsDebugDummy(int ClientId) const override;

#if defined(CONF_SSH)
	CSshServer m_SshServer;
#endif

	CEngineAntibobAbi m_Antibob;
	class CEngineAntibobAbi *Antibob() { return &m_Antibob; }

private:
#ifndef IN_CLASS_ENGINE_SERVER_SERVER
};
#endif
