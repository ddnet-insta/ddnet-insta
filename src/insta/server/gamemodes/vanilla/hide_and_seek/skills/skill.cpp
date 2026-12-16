#include "skill.h"

#include <engine/server.h>

#include <game/server/entities/character.h>
#include <game/server/player.h>

#include <algorithm>

CBaseSkill::CBaseSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo) :
	m_Player(Player),
	m_Weapon(Weapon),
	m_CooldownSeconds(CooldownSeconds),
	m_Ammo(Ammo)
{
	m_Seeker = m_Player.m_Seeker;
}

bool CBaseSkill::OnFireWeapon(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	const int Tick = Character.Server()->Tick();
	if(IsExpired() || Tick < m_CooldownEndTick)
		return false;

	const EActivation Activation = Activate(Character, Direction, MouseTarget, ProjStartPos);
	if(Activation == EActivation::IGNORED)
		return false;

	m_CooldownTicks = m_CooldownSeconds * Character.Server()->TickSpeed();
	m_CooldownEndTick = Tick + m_CooldownTicks;
	if(m_Ammo != UNLIMITED_AMMO)
		m_Ammo--;

	return Activation == EActivation::REPLACE_SHOT;
}

void CBaseSkill::OnTick(CCharacter &Character)
{
	Update(Character);

	if(IsExpired())
	{
		const bool Remove = true;
		Character.GiveWeapon(m_Weapon, Remove);
	}
}

float CBaseSkill::CooldownProgress(int Tick) const
{
	if(m_CooldownTicks <= 0)
		return 1.0f;
	return std::clamp(1.0f - (m_CooldownEndTick - Tick) / (float)m_CooldownTicks, 0.0f, 1.0f);
}

bool CBaseSkill::IsExpired() const
{
	return m_Ammo == 0;
}

bool CBaseSkill::OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) 
{
	return false;
}
