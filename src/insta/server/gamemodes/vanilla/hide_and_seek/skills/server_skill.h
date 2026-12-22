#ifndef GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SERVER_SKILL_H
#define GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SERVER_SKILL_H

#include "skill.h"

#include <optional>
#include <vector>

class CServerSkill : public ISkill
{
public:
	CServerSkill(class CGameContext *pGameServer, int CooldownSeconds, int Weapon);
	bool OnActivate() override;

	float CooldownProgress(int Tick) const override;
	bool IsExpired() const override;


	bool OnFireWeapon(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) override {return false;};
	void OnTick(CCharacter &Character) override {};
	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) override {return false;};

protected:
	class CGameContext *GameServer() {return m_pGameServer;};

	virtual bool Activate();
	std::optional<vec2> RandomAirPos();
	std::vector<bool> ReachableTiles(class CCollision *pCol);

private:

	class CGameContext *m_pGameServer = nullptr;
	int m_CooldownSeconds;
	int m_Weapon;
	int m_CooldownTicks = 0;
	int m_CooldownEndTick = 0;

	class CHideAndSeekPickup *m_pPickup = nullptr;
};

#endif
