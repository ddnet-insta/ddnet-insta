#ifndef GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SKILL_SET_H
#define GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SKILL_SET_H

#include "skill.h"

#include <generated/protocol.h>

#include <base/vmath.h>

#include <engine/shared/config.h>

#include <array>
#include <memory>


enum class ESkill
{
	HIDE,
	SEEKER,
};

struct SSkillParams
{
	int m_CooldownSeconds = 0;
	int m_Ammo = -1; // unlimited << NOTE this bad
};

class CSkillSet
{
public:

	template<class TSkill>
	void Give(const CPlayer &Player, int Weapon, int CooldownSeconds, int Ammo = -1)
	{
		auto &pSkill = m_apSkills[Weapon];
		if(!pSkill || pSkill->IsExpired())
			pSkill = std::make_unique<TSkill>(Player, CooldownSeconds, Weapon, Ammo);
	}
	void Clear();

	bool OnFireWeapon(CCharacter &Character, int &Weapon, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos);
	void OnWeaponPickup(CCharacter &Character, int Weapon);
	void OnTick(CCharacter &Character);
	float CooldownProgress(int Weapon, int Tick) const;
	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, int &Weapon, CCharacter &Character); 
	

private:
	std::array<std::unique_ptr<ISkill>, NUM_WEAPONS> m_apSkills;

	const CConfig *Config() {return &g_Config;}
};

#endif
