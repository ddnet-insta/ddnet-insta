#include "lms.h"

#include <base/log.h>

#include <engine/shared/config.h>

#include <generated/protocol.h>

#include <game/server/entities/character.h>
#include <game/server/gamecontext.h>
#include <game/server/gamecontroller.h>
#include <game/server/player.h>

#include <insta/server/gamemodes/vanilla/dm/dm.h>

CGameControllerLms::CGameControllerLms(CGameContext *pGameServer) :
	CGameControllerDM(pGameServer)
{
	m_GameFlags = protocol7::GAMEFLAG_SURVIVAL;
	m_pGameType = "LMS*";
	m_DefaultWeapon = WEAPON_GUN;

	m_pStatsTable = "lms";
	m_pExtraColumns = nullptr; // new CLmsColumns();
	Db()->Stats()->SetExtraColumns(m_pExtraColumns);
	Db()->Stats()->CreateTable(m_pStatsTable);

	m_pDeadSpecController = new CDeadSpecController(this, pGameServer);
}

CGameControllerLms::~CGameControllerLms() = default;

void CGameControllerLms::OnCharacterSpawn(CCharacter *pChr)
{
	CGameControllerDM::OnCharacterSpawn(pChr);

	// give start equipment
	pChr->IncreaseArmor(5);
	pChr->GiveWeapon(WEAPON_SHOTGUN);
	pChr->GiveWeapon(WEAPON_GRENADE);
	pChr->GiveWeapon(WEAPON_LASER);
	pChr->SetWeaponAmmo(WEAPON_SHOTGUN, 10);
	pChr->SetWeaponAmmo(WEAPON_GRENADE, 10);
	pChr->SetWeaponAmmo(WEAPON_LASER, 5);
}

void CGameControllerLms::DoTeamChange(class CPlayer *pPlayer, int Team, bool DoChatMsg)
{
	CGameControllerDM::DoTeamChange(pPlayer, Team, DoChatMsg);
	CheckStartGame();
}

void CGameControllerLms::OnPlayerConnect(CPlayer *pPlayer)
{
	CGameControllerDM::OnPlayerConnect(pPlayer);

	if(m_GameRunning)
	{
		CPlayer *pBest = GetInGamePlayerWithHighestSpree();
		int FollowId = -1;
		if(pBest && pBest->GetCid() != pPlayer->GetCid())
		{
			FollowId = pBest->GetCid();
		}
		m_pDeadSpecController->KillPlayer(pPlayer, FollowId);
	}

	CheckStartGame();
}

void CGameControllerLms::CheckStartGame()
{
	if(m_GameRunning)
		return;
	if(!HasEnoughPlayers())
		return;

	m_GameRunning = true;
	int Seconds = std::max(Config()->m_SvCountdownRoundStart, 3);
	DoWarmup(Seconds);
}

void CGameControllerLms::OnKill(class CPlayer *pVictim, class CPlayer *pKiller, int Weapon)
{
	CGameControllerDM::OnKill(pVictim, pKiller, Weapon);

	if(!m_GameRunning)
		return;

	m_pDeadSpecController->KillPlayer(pVictim, pKiller->GetCid());
}

int CGameControllerLms::OnCharacterDeath(class CCharacter *pVictim, class CPlayer *pKiller, int Weapon)
{
	CGameControllerDM::OnCharacterDeath(pVictim, pKiller, Weapon);

	if(!m_GameRunning)
		return 0;

	if(Weapon == WEAPON_WORLD)
	{
		m_pDeadSpecController->KillPlayer(pVictim->GetPlayer(), -1);
	}
	return 0;
}

bool CGameControllerLms::IsWinner(const CPlayer *pPlayer, char *pMessage, int SizeOfMessage)
{
	if(pMessage && SizeOfMessage)
		pMessage[0] = '\0';

	// you can only win as last alive player
	// used for disconnect IsWinner check
	if(NumNonDeadActivePlayers() > 1)
		return false;
	if(pPlayer->GetTeam() == TEAM_SPECTATORS)
		return false;
	if(pPlayer->m_IsDead)
		return false;
	// there are no winners during waiting for players phase
	if(!m_GameRunning)
		return false;

	return true;
}

void CGameControllerLms::OnRoundStart()
{
	CGameControllerDM::OnRoundStart();

	// bring killed players back to their teams
	m_pDeadSpecController->RespawnAllPlayers();

	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;
		if(pPlayer->GetTeam() == TEAM_SPECTATORS)
			continue;

		pPlayer->m_RespawnTick = Server()->Tick();
		pPlayer->Respawn();
	}
}

bool CGameControllerLms::DoWincheckRound()
{
	// also allow winning by reaching scorelimit
	// if sv_scorelimit is set
	// https://github.com/ddnet-insta/ddnet-insta/issues/274
	if(IGameController::DoWincheckRound())
		return true;

	if(IsWarmup())
		return false;
	if(!m_GameRunning)
		return false;

	if(NumNonDeadActivePlayers() <= 1)
	{
		for(CPlayer *pPlayer : GameServer()->m_apPlayers)
		{
			if(!pPlayer)
				continue;

			// this player ended the round
			if(IsWinner(pPlayer, nullptr, 0))
			{
				break;
			}
		}

		m_GameRunning = false;
		EndRound();
		m_pDeadSpecController->RespawnAllPlayers();

		return true;
	}
	return false;
}

REGISTER_GAMEMODE(lms, CGameControllerLms(pGameServer));
