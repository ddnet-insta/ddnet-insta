#include "skill_set.h"
#include "skills.h"
#include <game/server/entities/character.h>

#include <utility>

void CSkillSet::Clear()
{
	for(auto &pSkill : m_apSkills)
		pSkill.reset();
}

bool CSkillSet::OnFireWeapon(CCharacter &Character, int &Weapon, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	auto &pSkill = m_apSkills[Weapon];
	if(!pSkill)
		return false;

	const bool ReplaceShot = pSkill->OnFireWeapon(Character, Direction, MouseTarget, ProjStartPos);
	return ReplaceShot;
}

void CSkillSet::OnWeaponPickup(CCharacter &Character, int Weapon)
{
	const CPlayer *pPlayer = Character.GetPlayer();
	if(pPlayer == nullptr)
		return;

	switch(Weapon)
	{
		case WEAPON_GRENADE:
			Give<CGrenadeSkill>(*pPlayer, Weapon, Config()->m_SvAbilityCoolDown, 1);
			break;
		case WEAPON_GUN:
			Give<CGunSkill>(*pPlayer, Weapon, Config()->m_SvAbilityCoolDown);
		default:
			return; break;
	}
}


bool CSkillSet::OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, int &Weapon, CCharacter &Character) 
{
	auto &pSkill = m_apSkills[Weapon];

	if(pSkill)
		return pSkill->OnCharacterTakeDamage(Force, Dmg, From, Character);

	return false;
}

void CSkillSet::OnTick(CCharacter &Character)
{
	for(auto &pSkill : m_apSkills)
		if(pSkill)
			pSkill->OnTick(Character);
}

float CSkillSet::CooldownProgress(int Weapon, int Tick) const
{
	const auto &pSkill = m_apSkills[Weapon];
	return pSkill ? pSkill->CooldownProgress(Tick) : 1.0f;
}

