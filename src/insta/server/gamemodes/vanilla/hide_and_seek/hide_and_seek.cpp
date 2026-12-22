#include "hide_and_seek.h"

#include "skills/skills.h"
#include "skills/server_skill.h"

#include <base/str.h>

#include <engine/shared/config.h>

#include <game/mapitems.h>
#include <game/server/entities/character.h>
#include <game/server/entities/pickup.h>
#include <game/server/gamecontext.h>
#include <game/server/player.h>

#include <insta/server/entities/ddnet_pvp/vanilla_projectile.h>

#include <random>

std::mt19937
	CGameControllerHideAndSeek::M_S_RANDOM_ENGINE(std::random_device{}());

CGameControllerHideAndSeek::CGameControllerHideAndSeek(
	CGameContext *pGameServer) :
	CGameControllerDDRace(pGameServer)
{
	// if you do not need team red/blue or the red and blue flag from ctf
	// just do m_GameFlags = 0;
	m_GameFlags = 0;
	m_pGameType = "h&s";
	m_DefaultWeapon = WEAPON_GUN;

	m_GameState = WAITING;

	m_pStatsTable = "hide_and_seek";
	m_pExtraColumns = nullptr; // new CHideAndSeekColumns();

	//	m_pSqlStats->SetExtraColumns(m_pExtraColumns);
	//	m_pSqlStats->CreateTable(m_pStatsTable);

	m_StartingTime = 10;

	m_pServerSkills[WEAPON_GRENADE] = new CServerSkill(pGameServer, 10, WEAPON_GRENADE);
	m_pServerSkills[WEAPON_LASER] = new CServerSkill(pGameServer, 10, WEAPON_LASER);
	m_pServerSkills[WEAPON_SHOTGUN] = new CServerSkill(pGameServer, 10, WEAPON_SHOTGUN);
	m_pServerSkills[WEAPON_GUN] = new CServerSkill(pGameServer, 10, WEAPON_GUN);
	m_pServerSkills[WEAPON_HAMMER] = new CServerSkill(pGameServer, 10, WEAPON_HAMMER);
}

CGameControllerHideAndSeek::~CGameControllerHideAndSeek() = default;

void CGameControllerHideAndSeek::OnCharacterSpawn(class CCharacter *pChr)
{
	CGameControllerDDRace::OnCharacterSpawn(pChr);

	// give default weapons
	pChr->GiveWeapon(WEAPON_HAMMER, false, -1);
	pChr->GiveWeapon(WEAPON_GUN, false, -1);

	if(pChr->GetPlayer())
		ResetSkills(pChr->GetPlayer());

	if(m_GameState == RUNNING)
	{
		pChr->Pause(true);
		if(pChr->GetPlayer())
			pChr->GetPlayer()->Pause(CPlayer::PAUSE_SPEC, true);
	}
}

void CGameControllerHideAndSeek::OnPlayerDisconnect(class CPlayer *pPlayer, const char *pReason)
{
	m_aSkillSets[pPlayer->GetCid()].Clear();
	CGameControllerDDRace::OnPlayerDisconnect(pPlayer, pReason);
}

void CGameControllerHideAndSeek::ResetSkills(const CPlayer *pPlayer)
{
	CSkillSet &SkillSet = m_aSkillSets[pPlayer->GetCid()];
	SkillSet.Clear();
	SkillSet.Give<CGunSkill>(*pPlayer, WEAPON_GUN, Config()->m_SvAbilityCoolDown);
	SkillSet.Give<CHammerSkill>(*pPlayer, WEAPON_HAMMER, -1);
}

void CGameControllerHideAndSeek::OnInit(bool ServerStart)
{
}

void CGameControllerHideAndSeek::Tick()
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		SetSkin(pPlayer);

		CCharacter *pChr = pPlayer->GetCharacter();
		if(!pChr)
			continue;

		CSkillSet &SkillSet = m_aSkillSets[pPlayer->GetCid()];
		SkillSet.OnTick(*pChr);

		float Progress = SkillSet.CooldownProgress(pChr->GetActiveWeapon(), Server()->Tick());

		pChr->SetArmor(static_cast<int>(Progress * 10.0f));
	}

	if(m_GameState == WAITING)
	{
		int CountPlayer = 0;
		for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
			if(pPlayer && pPlayer->IsPlaying())
				CountPlayer++;

		if(CountPlayer > 1)
		{
			m_StartStartingTick = Server()->Tick();
			m_GameState = STARTING;
		}
	}
	if(m_GameState == STARTING)
	{
		if(((Server()->Tick() - m_StartStartingTick) * Server()->TickSpeed()) >= m_StartingTime)
		{
			MakeRandomSeeker(Config()->m_SvNumSeekers);

			KillAllPlayers();
			m_StartCountigTick = Server()->Tick();
			m_GameState = COUNTING;
		}
	}
	if(m_GameState == COUNTING)
	{
		for(const int &SeekerId : m_vSeekerIds)
		{
			CPlayer *pSeaker = GameServer()->m_apPlayers[SeekerId];
			if(pSeaker && pSeaker->GetCharacter())
			{
				pSeaker->GetCharacter()->SetDeepFrozen(true);
			}
		}

		HidePlayers();

		if((Server()->Tick() - m_StartCountigTick) / Server()->TickSpeed() >= Config()->m_SvCountingTime)
		{
			for(const int &SeekerId : m_vSeekerIds)
			{
				CPlayer *pSeaker = GameServer()->m_apPlayers[SeekerId];
				if(pSeaker && pSeaker->GetCharacter())
					pSeaker->GetCharacter()->SetDeepFrozen(false);
			}
			m_StartRoundTick = Server()->Tick();
			m_GameState = RUNNING;
		}
	}
	if(m_GameState == RUNNING)
	{
		HidePlayers();
		
		for(auto *pServerSkill : m_pServerSkills)
		{
			if(pServerSkill)
				pServerSkill->OnActivate();
		}

		if(DoEndRound())
		{
			EndRound();
			m_GameState = ENDING;
		}
	}
	if(m_GameState == ENDING)
	{
		m_StartStartingTick = Server()->Tick();
		m_GameState = WAITING;
	}

	m_CurTime = Server()->Tick() / Server()->TickSpeed();

	if(IsTimeInterval(1))
		DisplayBroadcast();
}

void CGameControllerHideAndSeek::DisplayBroadcast()
{
	if(m_GameState == WAITING)
		GameServer()->SendBroadcast("Waiting others                                                                                                        ", -1);
	int Seconds;
	switch(m_GameState)
	{
	case STARTING:
		Seconds = m_StartingTime - (Server()->Tick() - m_StartStartingTick) / Server()->TickSpeed();
		break;
	case COUNTING:
		Seconds = Config()->m_SvCountingTime - (Server()->Tick() - m_StartCountigTick) / Server()->TickSpeed();
		break;
	case RUNNING:
		Seconds = Config()->m_SvRoundTime - (Server()->Tick() - m_StartRoundTick) / Server()->TickSpeed();
		break;
	default: return;
	}

	if(Seconds)
	{
		char Min[8], Sec[8], aTimer[128], aBuf[256];
		const int S = Seconds % 60;
		const int M = Seconds / 60;

		str_format(Sec, sizeof(Sec), (S < 10) ? "0%d" : "%d", S);
		str_format(Min, sizeof(Min), (M < 10) ? "0%d" : "%d", M);
		str_format(aTimer, sizeof(aTimer), "%s:%s                                                                                                        ", Min, Sec);
		switch(m_GameState)
		{
		case STARTING: str_format(aBuf, sizeof(aBuf), "Starting %s", aTimer); break;
		case COUNTING: str_format(aBuf, sizeof(aBuf), "Hide!! %s", aTimer); break;
		case RUNNING: str_format(aBuf, sizeof(aBuf), "Lost %s", aTimer); break;
		default: return;
		}
		GameServer()->SendBroadcast(aBuf, -1);
	}
}

void CGameControllerHideAndSeek::StartRound()
{
}

void CGameControllerHideAndSeek::EndRound()
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		if((Server()->Tick() - m_StartRoundTick) >= (Config()->m_SvRoundTime * Server()->TickSpeed()))
		{
			if(pPlayer->IsPlaying() && !pPlayer->m_Seeker && !pPlayer->IsPaused() && !pPlayer->m_IsDead)
				pPlayer->IncrementScore();
		}
	}

	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer)
		{
			pPlayer->m_Seeker = false;
			pPlayer->m_LastUseAbilityTick = 0;
			ResetSkills(pPlayer);
		}
	m_vSeekerIds.clear();
}

bool CGameControllerHideAndSeek::DoEndRound()
{
	int CountLive = 0;
	int CountSeekers = 0;
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		if(!pPlayer->IsPaused() && !pPlayer->m_Seeker && pPlayer->GetTeam() != TEAM_SPECTATORS)
		{
			CountLive++;
		}
		if(!pPlayer->IsPaused() && pPlayer->m_Seeker && pPlayer->GetTeam() != TEAM_SPECTATORS)
		{
			CountSeekers++;
		}
	}

	if(CountLive <= 0 || CountSeekers <= 0)
	{
		return true;
	}

	if((Server()->Tick() - m_StartRoundTick) >= (Config()->m_SvRoundTime * Server()->TickSpeed()))
	{
		return true;
	}

	return false;
}

void CGameControllerHideAndSeek::HidePlayers()
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer || !pPlayer->GetCharacter())
			continue;

		auto Hide = [pPlayer](bool Hide) {
			pPlayer->GetCharacter()->SetCollisionDisabled(Hide);
			pPlayer->m_Hidden = Hide;
		};

		if(pPlayer->m_HideTime > 0)
		{
			Hide(true);
			pPlayer->m_HideTime--;
		}
		else
			Hide(false);

		if(IsHookedByOther(pPlayer))
			Hide(false);
	}
}

bool CGameControllerHideAndSeek::IsHookedByOther(CPlayer *pPlayer)
{
	for(CPlayer *pOtherPlayer : GameServer()->m_apPlayers)
	{
		if(!pOtherPlayer || pOtherPlayer->GetCid() == pPlayer->GetCid())
			continue;

		if(pOtherPlayer->GetCharacter() && pOtherPlayer->m_Seeker)
		{
			CPlayer *pHookedPlayer = GetPlayerOrNullptr(
				pOtherPlayer->GetCharacter()->HookedPlayer());
			if(!pHookedPlayer)
				continue;
			if(pHookedPlayer->GetCid() == pPlayer->GetCid())
			{
				return true;
			}
		}
	}

	return false;
}

void CGameControllerHideAndSeek::KillAllPlayers()
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		if(pPlayer->IsPaused())
			pPlayer->Pause(CPlayer::PAUSE_NONE, true);

		pPlayer->KillCharacter();
	}
}

void CGameControllerHideAndSeek::SetSkin(CPlayer *pPlayer)
{
	if(!pPlayer)
		return;

	if(pPlayer->m_Hidden)
	{
		pPlayer->m_SkinInfoManager.SetSkinName(
			ESkinPrio::HIGH, Config()->m_SvHiddenSkin);
		return;
	}

	if(pPlayer->m_Seeker)
	{
		pPlayer->m_SkinInfoManager.SetSkinName(
			ESkinPrio::HIGH, Config()->m_SvSeekerSkin);
		return;
	}

	char aBuf[16];
	pPlayer->m_SkinInfoManager.SkinName(aBuf, sizeof(aBuf));
	if(str_comp(aBuf, Config()->m_SvSeekerSkin) == 0 || str_comp(aBuf, Config()->m_SvHiddenSkin) == 0)
	{
		pPlayer->m_SkinInfoManager.SetSkinName(ESkinPrio::HIGH, "default");
		return;
	}

	pPlayer->m_SkinInfoManager.UnsetAll(ESkinPrio::HIGH);
}

bool CGameControllerHideAndSeek::OnFireWeapon(
	CCharacter &Character, int &Weapon, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos)
{
	CPlayer *pPlayer = Character.GetPlayer();
	if(pPlayer && m_aSkillSets[pPlayer->GetCid()].OnFireWeapon(Character, Weapon, Direction, MouseTarget, ProjStartPos))
		return true;

	return CGameControllerDDRace::OnFireWeapon(Character, Weapon, Direction, MouseTarget, ProjStartPos);
}

bool CGameControllerHideAndSeek::SkipDamage(
	int Dmg, int From, int Weapon, const CCharacter *pCharacter, bool &ApplyForce)
{
	const CPlayer *pPlayer = GetPlayerOrNullptr(From);
	if(m_GameState == RUNNING || m_GameState == COUNTING)
	{
		if(pPlayer && !pPlayer->m_Seeker && pCharacter->GetPlayer() && !pCharacter->GetPlayer()->m_Seeker && Weapon == WEAPON_HAMMER)
		{
			ApplyForce = true;
		}
	}
	return true;
}

bool CGameControllerHideAndSeek::OnCharacterTakeDamage(
	vec2 &Force, int &Dmg, int &From, int &Weapon, CCharacter &Character)
{
	bool ApplyForce = false;

	if(SkipDamage(Dmg, From, Weapon, &Character, ApplyForce))
	{
		Dmg = 0;
	}

	for(const auto *pPlayer : GameServer()->m_apPlayers)
	{
		if(pPlayer)
			return m_aSkillSets[pPlayer->GetCid()].OnCharacterTakeDamage(Force, Dmg, From, Weapon, Character);
	}

	return ApplyForce;
}

void CGameControllerHideAndSeek::OnWeaponPickup(CCharacter &Character, int Weapon)
{
	CPlayer *pPlayer = Character.GetPlayer();
	if(pPlayer)
		m_aSkillSets[pPlayer->GetCid()].OnWeaponPickup(Character, Weapon);
}

void CGameControllerHideAndSeek::HandleCharacterTiles(
	CCharacter *pChr, int MapIndex)
{
	if(pChr && pChr->GetPlayer() && GameServer()->Collision()->GetSwitchType(MapIndex) == TILE_FREEZE)
	{
		if(!pChr->GetPlayer()->m_Seeker)
		{
			if(pChr->GetPlayer()->m_HideTime < 5)
				pChr->GetPlayer()->m_HideTime = 2;
		}
	}
}

bool CGameControllerHideAndSeek::ForceNetworkClipping(
	const CEntity *pEntity, int SnappingClient, vec2 CheckPos)
{
	auto CallParent = [this, pEntity, SnappingClient, CheckPos]() {
		return CGameControllerDDRace::ForceNetworkClipping(
			pEntity, SnappingClient, CheckPos);
	};

	const CCharacter *pChr = dynamic_cast<const CCharacter *>(pEntity);
	if(!pChr || !pChr->GetPlayer())
		return CallParent();

	if(pChr->GetPlayer()->GetCid() != SnappingClient)
	{
		const CPlayer *pPlayer = GameServer()->m_apPlayers[SnappingClient];
		if(!pPlayer)
			return CallParent();

		if(m_GameState == COUNTING && pPlayer->m_Seeker && !pChr->GetPlayer()->m_Seeker)
		{
			return true;
		}
		if(pPlayer->m_Seeker)
		{
			return pChr->GetPlayer()->m_Hidden;
		}
	}

	return CallParent();
}

int CGameControllerHideAndSeek::SnapGameInfoExFlags2(int SnappingClient, int DDRaceFlags)
{
	return GAMEINFOFLAG2_HUD_AMMO | GAMEINFOFLAG2_HUD_HEALTH_ARMOR;
}

void CGameControllerHideAndSeek::SeekerAbility(CPlayer *pPlayer)
{
}

void CGameControllerHideAndSeek::MakeRandomSeeker(int Count)
{
	int aPlayingIds[MAX_CLIENTS] = {-1};
	int Players = 0;

	for(const auto &pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		bool Found = false;
		for(const int &pLastSeekerId : m_vLastSeekersIds)
		{
			if(pLastSeekerId == pPlayer->GetCid())
				Found = true;
		}
		if(Found)
		{
			continue;
		}

		if(!pPlayer->m_IsDead)
			aPlayingIds[Players++] = pPlayer->GetCid();
	}

	if(!m_vLastSeekersIds.empty() && aPlayingIds[0] < 0)
	{
		m_vLastSeekersIds.clear();
		MakeRandomSeeker(Count);
		return;
	}

	std::shuffle(aPlayingIds, aPlayingIds + Players, M_S_RANDOM_ENGINE);
	if(Count > Players)
	{
		if(!m_vLastSeekersIds.empty())
		{
			m_vLastSeekersIds.clear();
			MakeRandomSeeker(Count);
			return;
		}
		Count = Players - 1;
	}

	for(int i = 0; i < Count; i++)
	{
		GameServer()->m_apPlayers[aPlayingIds[i]]->m_Seeker = true;
		m_vSeekerIds.push_back(aPlayingIds[i]);
		m_vLastSeekersIds.push_back(aPlayingIds[i]);
	}
}

REGISTER_GAMEMODE(hide_and_seek, CGameControllerHideAndSeek(pGameServer));
