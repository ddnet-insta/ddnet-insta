#ifndef GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SERVER_SKILL_H
#define GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SERVER_SKILL_H

#include <base/vmath.h>

#include <vector>

class CServerSkill
{
public:
	CServerSkill(class CGameContext *pGameServer, int CooldownSeconds, int Weapon);

	bool OnActivate();
	void Reset();

private:
	class CGameContext *m_pGameServer;
	int m_CooldownSeconds;
	int m_Weapon;
	int m_CooldownEndTick = 0;
	class CHideAndSeekPickup *m_pPickup = nullptr;
	std::vector<vec2> m_vSpawnPositions;

	void RemovePickup();
	void FindSpawnPositions();
};

#endif
