#ifndef GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SKILL_H
#define GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_SKILLS_SKILL_H

#include <base/vmath.h>

class CCharacter;

class ISkill
{
public:
	virtual ~ISkill() = default;

	virtual bool OnFireWeapon(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) = 0;
	virtual void OnTick(CCharacter &Character) = 0;
	virtual bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) = 0;

	virtual float CooldownProgress(int Tick) const = 0;
	virtual bool IsExpired() const = 0;

	//server
	virtual bool OnActivate() = 0;
};

class CBaseSkill : public ISkill
{
public:
	static constexpr int UNLIMITED_AMMO = -1;

	bool OnFireWeapon(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) final;
	void OnTick(CCharacter &Character) final;
	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, CCharacter &Character) override;
	float CooldownProgress(int Tick) const final;
	bool IsExpired() const final;

	bool  OnActivate() override {return false;};

protected:
	/**
	 * @brief Result of CBaseSkill::Activate().
	 *
	 * Tells the base class whether to start the cooldown and use ammo,
	 * and whether the regular weapon shot still happens.
	 * IGNORED - Skill did not activate. No cooldown, no ammo used, the weapon fires as usual.
	 * KEEP_SHOT - Skill activated. Cooldown starts, ammo is used, the weapon fires as usual.
	 * REPLACE_SHOT - Skill activated. Cooldown starts, ammo is used, the regular shot is suppressed.
	 */
	enum class EActivation
	{
		IGNORED,
		KEEP_SHOT,
		REPLACE_SHOT,
	};

	CBaseSkill(const class CPlayer &Player, int CooldownSeconds, int Weapon, int Ammo = UNLIMITED_AMMO);

	virtual EActivation Activate(CCharacter &Character, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) = 0;
	virtual void Update(CCharacter &Character) {}

	bool m_Seeker = false;

	int m_Weapon;

private:
	const class CPlayer &m_Player;
	int m_CooldownSeconds;
	int m_Ammo;
	int m_CooldownTicks = 0;
	int m_CooldownEndTick = 0;
};

#endif
