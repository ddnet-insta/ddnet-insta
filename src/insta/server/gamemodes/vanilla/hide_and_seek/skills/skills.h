#ifndef GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SKILLS_H
#define GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SKILLS_H

#include "skill.h"

class CHammerSkill : public CBaseSkill
{
public:
	CHammerSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo = UNLIMITED_AMMO);
	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) override;

protected:
	EActivation Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) override;
	void Update(CCharacter &Character) override;
};

class CGunSkill : public CBaseSkill
{
public:
	CGunSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo = UNLIMITED_AMMO);

	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) override;

protected:
	EActivation Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) override;

	void Update(CCharacter &Character) override;

private:
	static constexpr int PROJECTILE_LIFE_TICKS = 999;
	static constexpr int DURATION_SECONDS = 3;
	int m_Shots = 0;
	const class CCharacter *m_pClosest = nullptr;

	EActivation SeekerActivate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos);
	EActivation HiderActivate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos);
};

class CGrenadeSkill : public CBaseSkill
{
public:
	CGrenadeSkill(const CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo = UNLIMITED_AMMO);

	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) override;

protected:
	EActivation Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) override;
	void Update(CCharacter &Character) override;

private:
};

#endif
