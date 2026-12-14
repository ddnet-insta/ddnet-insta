#ifndef INSTA_SERVER_GAMEMODES_VANILLA_LMS_LMS_H
#define INSTA_SERVER_GAMEMODES_VANILLA_LMS_LMS_H

#include <insta/server/gamemodes/vanilla/dm/dm.h>

class CGameControllerLms : public CGameControllerDM
{
public:
	CGameControllerLms(CGameContext *pGameServer);
	~CGameControllerLms() override;

	bool m_GameRunning = false;

	bool IsDeadSpecGameType() override { return true; }
	void OnRoundStart() override;
	void OnCharacterSpawn(class CCharacter *pChr) override;
	void DoTeamChange(class CPlayer *pPlayer, int Team, bool DoChatMsg) override;
	void OnPlayerConnect(CPlayer *pPlayer) override;
	void CheckStartGame();
	bool IsWinner(const CPlayer *pPlayer, char *pMessage, int SizeOfMessage) override;
	void OnKill(class CPlayer *pVictim, class CPlayer *pKiller, int Weapon) override;
	int OnCharacterDeath(class CCharacter *pVictim, class CPlayer *pKiller, int Weapon) override;
	bool DoWincheckRound() override;
};
#endif
