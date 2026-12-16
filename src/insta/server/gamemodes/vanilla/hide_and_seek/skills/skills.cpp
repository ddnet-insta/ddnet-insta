#include "skills.h"

#include <base/math.h>
#include <base/vmath.h>

#include <engine/server.h>

#include <insta/server/entities/ddnet_pvp/vanilla_projectile.h>
#include <insta/server/gamemodes/vanilla/hide_and_seek/hide_and_seek.h>

#include <game/server/entities/character.h>
#include <game/server/gamecontroller.h>
#include <game/server/gamecontext.h>
#include <game/server/player.h>

CHammerSkill::CHammerSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo) :
	CBaseSkill(Player, CooldownSeconds, Weapon, Ammo)
{
}


CBaseSkill::EActivation CHammerSkill::Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	return EActivation::IGNORED;
}

void CHammerSkill::Update(CCharacter &Character)
{
}

bool CHammerSkill::OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) 
{
	CPlayer *pPlayer = Character.GameServer()->m_pController->GetPlayerOrNullptr(From);
	
	if(pPlayer->m_Seeker && !Character.GetPlayer()->m_Seeker)
	{
		if(!Character.IsPaused())
		{
			pPlayer->IncrementScore();
			Character.Pause(true);
			Character.GetPlayer()->Pause(CPlayer::PAUSE_SPEC, true);
			Character.GameServer()->m_pController->SendDeathInfoMessage(&Character, pPlayer->GetCid(), m_Weapon, 0);
			Character.GameServer()->m_pController->SendDeathEvent(&Character, pPlayer->GetCid(), m_Weapon);
		}
	}
	return false;
}


CGunSkill::CGunSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo) :
	CBaseSkill(Player, CooldownSeconds, Weapon, Ammo)
{
}

CBaseSkill::EActivation CGunSkill::Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	if(m_Seeker)
		return SeekerActivate(Character, Direction, MouseTarget, ProjStartPos);
	else
	 	return HiderActivate(Character, Direction, MouseTarget, ProjStartPos);
}

CBaseSkill::EActivation CGunSkill::HiderActivate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	CPlayer *pPlayer = Character.GetPlayer();
	if(!pPlayer)
		return EActivation::IGNORED;

	pPlayer->m_HideTime = DURATION_SECONDS * Character.Server()->TickSpeed();
	Character.GameServer()->CreateSound(Character.GetPos(), SOUND_PLAYER_PAIN_LONG);
	return EActivation::KEEP_SHOT;
}

CBaseSkill::EActivation CGunSkill::SeekerActivate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	const vec2 Pos = Character.GetPos();
	CCharacter *pClosest = nullptr;
 
	for(CPlayer *pPlayer : Character.GameServer()->m_apPlayers)
	{
		if(!pPlayer || pPlayer->m_Seeker || !pPlayer->IsPlaying() || pPlayer->IsPaused())
			continue;
 
		CCharacter *pTarget = pPlayer->GetCharacter();
		if(pTarget && (!pClosest || distance(pTarget->GetPos(), Pos) < distance(pClosest->GetPos(), Pos)))
			pClosest = pTarget;
	}
 
	if(!pClosest)
		return EActivation::IGNORED;
 
	Character.GameServer()->CreatePlayerSpawn(pClosest->GetPos());
	Character.GameServer()->CreateSound(pClosest->GetPos(), SOUND_NINJA_FIRE);

	m_Shots += 5;
	m_Closest = pClosest->GetId();
 
	return EActivation::REPLACE_SHOT;
}

void CGunSkill::Update(CCharacter &Character)
{
	if(m_Shots > 0 && m_Seeker)
	{
		const vec2 Pos = Character.GetPos();
		const CPlayer *pPlayer = Character.GameServer()->m_pController->GetPlayerOrNullptr(m_Closest);
		if(!pPlayer)
			return;
	
		const CCharacter *pClosest = pPlayer->GetCharacter();
		if(!pClosest)
			return;

		const vec2 Direction = normalize(pClosest->GetPos() - Pos);
		const vec2 ProjStartPos = Pos + Direction * Character.GetProximityRadius() * 0.75;

		new CProjectile(
			Character.GameWorld(),
			WEAPON_GUN, // Type
			Character.GetPlayer()->GetCid(), // Owner
			ProjStartPos, // Pos
			Direction, // Dir
			PROJECTILE_LIFE_TICKS, // Span
			false, // Freeze
			false, // Explosive
			-1, // SoundImpact
			pClosest->GetPos() - Pos // InitDir
		);

		Character.GameServer()->CreateSound(Pos, SOUND_GUN_FIRE); // NOLINT(clang-analyzer-unix.Malloc)
		
		m_Shots--;
	}
}

bool CGunSkill::OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) 
{
	return false;
}

CGrenadeSkill::CGrenadeSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo) :
	CBaseSkill(Player, CooldownSeconds, Weapon, Ammo)
{
}

CBaseSkill::EActivation CGrenadeSkill::Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 0, 5);
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 90 * (pi / 180), 5);
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 180 * (pi / 180), 5);
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 270 * (pi / 180), 5);
	return EActivation::KEEP_SHOT;
}

void CGrenadeSkill::Update(CCharacter &Character)
{
}

bool CGrenadeSkill::OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) 
{
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 0, 5);
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 90 * (pi / 180), 5);
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 180 * (pi / 180), 5);
	Character.GameServer()->CreateDamageInd(Character.GetPos(), 270 * (pi / 180), 5);
	return false;
}
