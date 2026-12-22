#ifndef GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_HIDE_AND_SEEK_H
#define GAME_SERVER_GAMEMODES_HIDE_AND_SEEK_HIDE_AND_SEEK_H

#include "skills/skill_set.h"

#include <game/server/gamemodes/ddrace/ddrace/ddrace.h>

#include <random>

class CGameControllerHideAndSeek : public CGameControllerDDRace
{
public:
	enum EGameState : int
	{
		WAITING,
		STARTING,
		COUNTING,
		RUNNING,
		ENDING,
		NUM_STATES
	} m_GameState;

	CGameControllerHideAndSeek(CGameContext *pGameServer);
	~CGameControllerHideAndSeek() override;

	int SnapGameInfoExFlags2(int SnappingClient, int DDRaceFlags) override;

	void OnInit(bool ServerStart) override;
	void Tick() override;
	void OnCharacterSpawn(class CCharacter *pChr) override;
	void OnPlayerDisconnect(class CPlayer *pPlayer, const char *pReason) override;
	void OnWeaponPickup(class CCharacter &Character, int Weapon) override;
	bool SkipDamage(int Dmg, int From, int Weapon, const CCharacter *pCharacter, bool &ApplyForce) override;
	bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, int &Weapon, CCharacter &Character) override;
	bool OnFireWeapon(CCharacter &Character, int &Weapon, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) override;
	void HandleCharacterTiles(class CCharacter *pChr, int MapIndex) override;
	bool ForceNetworkClipping(const CEntity *pEntity, int SnappingClient, vec2 CheckPos) override;

private:
	int m_CurTime;

	CSkillSet m_aSkillSets[MAX_CLIENTS];

	void ResetSkills(const class CPlayer *pPlayer);

	std::array<std::unique_ptr<class CServerSkill>, NUM_WEAPONS> m_apServerSkills;

	std::vector<int> m_vSeekerIds; //TODO: In future we need one more seekers
	std::vector<int> m_vLastSeekersIds;

	int m_StartStartingTick;
	int m_StartingTime; // TODO: Move in to Config();

	int m_StartCountigTick;

	int m_StartRoundTick;
	void StartRound() override;
	void EndRound() override;
	bool DoEndRound();

	void KillAllPlayers();

	void HidePlayers();
	bool IsHookedByOther(class CPlayer *pPlayer);
	void MakeRandomSeeker(int Count);

	void SetSkin(class CPlayer *pPlayer);

	void SeekerAbility(class CPlayer *pPlayer);

	void DisplayBroadcast();
	bool IsTimeInterval(const int Seconds) const { return Server()->Tick() % (Server()->TickSpeed() * Seconds) == 0; }
	static std::mt19937 M_S_RANDOM_ENGINE;
};
#endif
