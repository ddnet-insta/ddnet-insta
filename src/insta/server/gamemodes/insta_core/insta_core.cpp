#include "insta_core.h"

#include <base/dbg.h>
#include <base/io.h>
#include <base/log.h>
#include <base/net.h>
#include <base/time.h>

#include <engine/console.h>
#include <engine/server/server.h>
#include <engine/shared/config.h>
#include <engine/shared/linereader.h>
#include <engine/shared/network.h>
#include <engine/shared/packer.h>
#include <engine/shared/protocol.h>

#include <generated/protocol.h>
#include <generated/protocol7.h>

#include <game/gamecore.h>
#include <game/server/entities/character.h>
#include <game/server/gamecontroller.h>
#include <game/server/gamemodes/ddnet.h>
#include <game/server/player.h>
#include <game/server/score.h>
#include <game/server/teams.h>
#include <game/version.h>

#include <insta/server/antibob.h>
#include <insta/server/db/insta.h>
#include <insta/server/entities/flag.h>
#include <insta/server/entities/text/laser.h>
#include <insta/server/entities/text/projectile.h>
#include <insta/server/enums.h>
#include <insta/server/ip_storage.h>
#include <insta/server/structs.h>
#include <insta/server/version.h>

#include <optional>

CGameControllerInstaCore::CGameControllerInstaCore(class CGameContext *pGameServer) :
	CGameControllerDDNet(pGameServer)
{
	log_info("ddnet-insta", "initializing insta core ...");

	UpdateSpawnWeapons(true, true);
	m_vFrozenQuitters.clear();
	m_vIpRatelimits.clear();
	g_AntibobContext.m_pConsole = Console();

	m_vMysteryRounds.clear();
	if(Config()->m_SvMysteryRoundsFileName[0] != '\0')
	{
		CLineReader LineReader;
		if(!LineReader.OpenFile(GameServer()->m_pStorage->OpenFile(Config()->m_SvMysteryRoundsFileName, IOFLAG_READ, IStorage::TYPE_ALL)))
		{
			log_error("server", "failed to open mystery rounds file  '%s'", Config()->m_SvMysteryRoundsFileName);
			return;
		}
		while(const char *pLine = LineReader.Get())
		{
			if(str_length(pLine) && pLine[0] != '#')
				m_vMysteryRounds.emplace_back(pLine);
		}
	}

	log_info("ddnet-insta", "connecting to database ...");
	// set the stats table to the gametype name in all lowercase
	// if you want to track stats in a sql database for that gametype
	m_pStatsTable = "";
	m_pInstaDatabase = new CDbInsta(GameServer(), ((CServer *)Server())->DbPool());
	m_pExtraColumns = nullptr;
	Db()->Stats()->SetExtraColumns(m_pExtraColumns);
}

CGameControllerInstaCore::~CGameControllerInstaCore()
{
	log_info("ddnet-insta", "shutting down insta core ...");
	if(m_pDeadSpecController)
	{
		delete m_pDeadSpecController;
		m_pDeadSpecController = nullptr;
	}

	// TODO: we have to make sure to block all operations and save everything if sv_gametype is switched
	//       there should be no data loss no matter in which state and how often the controller is recreated
	//
	//       this also has to save player sprees that were not ended yet!
	dbg_msg("ddnet-insta", "cleaning up database connection ...");
	if(Db()->Stats())
	{
		delete m_pInstaDatabase;
		m_pInstaDatabase = nullptr;
	}

	if(m_pExtraColumns)
	{
		delete m_pExtraColumns;
		m_pExtraColumns = nullptr;
	}

	if(m_pExtraAccountTableController)
	{
		delete m_pExtraAccountTableController;
		m_pExtraAccountTableController = nullptr;
	}
}

void CGameControllerInstaCore::SendChatTarget(int To, const char *pText, int Flags) const
{
	GameServer()->SendChatTarget(To, pText, Flags);
}

void CGameControllerInstaCore::SendChat(int ClientId, int Team, const char *pText, int SpamProtectionClientId, int Flags)
{
	GameServer()->SendChat(ClientId, Team, pText, SpamProtectionClientId, Flags);
}

void CGameControllerInstaCore::SendChatSpectators(const char *pMessage, int Flags)
{
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;
		if(pPlayer->GetTeam() != TEAM_SPECTATORS)
			continue;
		bool Send = (Server()->IsSixup(pPlayer->GetCid()) && (Flags & CGameContext::FLAG_SIXUP)) ||
			    (!Server()->IsSixup(pPlayer->GetCid()) && (Flags & CGameContext::FLAG_SIX));
		if(!Send)
			continue;

		GameServer()->SendChat(pPlayer->GetCid(), TEAM_ALL, pMessage, -1, Flags);
	}
}

void CGameControllerInstaCore::OnInfoChatCmd(IConsole::IResult *pResult, void *pUserData)
{
	log_info("chatresp", "DDNet-insta " DDNET_INSTA_VERSIONSTR " by ChillerDragon");
	log_info("chatresp", "https://github.com/ddnet-insta/ddnet-insta/");
	log_info("chatresp", "built on: " DDNET_INSTA_BUILD_DATE);
	if(GIT_SHORTREV_HASH)
	{
		char aBuf[64];
		str_format(aBuf, sizeof(aBuf), "Git revision hash: %s", GIT_SHORTREV_HASH);
		log_info("chatresp", "%s", aBuf);
	}
	log_info("chatresp", "based on: DDraceNetwork " GAME_VERSION);
	log_info("chatresp", "For more info: /cmdlist");
}

void CGameControllerInstaCore::OnCreditsChatCmd(IConsole::IResult *pResult, void *pUserData)
{
	// fallback to project wide credits
	// if the mode did not set specific ones
	// but it is recommended that every mode defines their own credits
	// these project wide credits can be fetched with "/credits_insta"
	GameServer()->PrintInstaCredits();
}

bool CGameControllerInstaCore::OnTeamChatCmd(IConsole::IResult *pResult)
{
	CPlayer *pPlayer = GetPlayerOrNullptr(pResult->m_ClientId);
	if(!pPlayer)
		return false;

	if(!g_Config.m_SvAllowDDRaceTeamChange)
	{
		log_info("chatresp", "The /team chat command is currently disabled.");
		return true;
	}

	return CGameControllerDDNet::OnTeamChatCmd(pResult);
}

void CGameControllerInstaCore::OnKillChatCmd(IConsole::IResult *pResult, void *pUserData)
{
	if(!g_Config.m_SvAllowSelfkill)
	{
		log_info("chatresp", "Self kill is disabled");
		return;
	}

	IGameController::OnKillChatCmd(pResult, pUserData);
}

void CGameControllerInstaCore::OnReset()
{
	CGameControllerDDNet::OnReset();

	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		pPlayer->m_IsReadyToPlay = true;
		pPlayer->m_ScoreStartTick = Server()->Tick();
		pPlayer->m_RespawnTick = Server()->Tick() + Server()->TickSpeed() / 2;
		ResetPlayerScore(pPlayer);
	}
}

void CGameControllerInstaCore::OnInit(bool ServerStart)
{
	if(ServerStart)
	{
		GameServer()->m_ServerPortOnLaunch = g_Config.m_SvPort;
	}

	CheckAccountsConfig(); // can activate sv_accounts

	if(g_Config.m_SvAccounts)
	{
		CreateAccountsTable();

		dbg_assert(g_Config.m_SvPort != 0, "sv_port can not be 0 when sv_accounts is on! Otherwise wrong accounts get logged out");
		dbg_assert(GameServer()->GetHostname(nullptr, 0), "sv_hostname can not be empty when sv_accounts is on! Otherwise wrong accounts get logged out");

		if(ServerStart)
		{
			// cleanup stale accounts
			Db()->Accounts()->LogoutAllOnCurrentServer();

			// this should do nothing because it only affects in game
			// accounts which there should be none on server start
			// this is just here to make sure that
			// we never have in game accounts logged in
			// while logged_in is 0 in the db
			// if this branch gets executed somehow later in the
			// lifetime of the server because of some bug
			LogoutAllAccounts();
		}
	}
}

void CGameControllerInstaCore::OnPlayerConnect(CPlayer *pPlayer)
{
	if(m_pDeadSpecController)
		m_pDeadSpecController->OnPlayerConnect(pPlayer);
	IGameController::OnPlayerConnect(pPlayer);
	m_InvalidateConnectedIpsCache = true;

	int ClientId = pPlayer->GetCid();
	CIpStorage *pIpStorage = GameServer()->m_IpStorageController.FindEntry(Server()->ClientAddr(ClientId));
	if(pIpStorage)
	{
		char aAddr[512];
		net_addr_str(Server()->ClientAddr(ClientId), aAddr, sizeof(aAddr), false);
		log_info(
			"ddnet-insta",
			"player cid=%d name='%s' ip=%s loaded ip storage (in total there are %" PRIzu " entries)",
			ClientId,
			Server()->ClientName(ClientId),
			aAddr,
			GameServer()->m_IpStorageController.Entries().size());
		pPlayer->m_IpStorage = *pIpStorage;
	}

	if((Server()->Tick() - GameServer()->m_NonEmptySince) / Server()->TickSpeed() < 20)
	{
		pPlayer->m_VerifiedForChat = true;
	}

	pPlayer->m_DisplayName.SetWantedName(Server()->ClientName(ClientId));
	const char *pWantedName = pPlayer->m_DisplayName.WantedName();
	pPlayer->m_DisplayName.SetLastBroadcastedName(pWantedName);

	if(g_Config.m_SvClaimableNames)
	{
		if(!Db()->Accounts()->CheckNameClaimed(ClientId, pWantedName))
			log_error("ddnet-insta", "failed to lookup name");

		// sets (..) prefix for now
		Server()->SetClientName(ClientId, pPlayer->m_DisplayName.DisplayName());
	}

	RestoreFreezeStateOnRejoin(pPlayer);
	PrintConnect(pPlayer, pWantedName);
	if(!Server()->ClientPrevIngame(ClientId))
	{
		PrintModWelcome(pPlayer);
	}

	pPlayer->ResetStats();

	// init the player
	Score()->PlayerData(ClientId)->Reset();

	// start db worker thread to lookup ddnet race time
	Score()->LoadPlayerData(ClientId);

	// start db worker thread to lookup ddnet-insta stats
	LoadNewPlayerNameData(pPlayer);

	if(!Server()->ClientPrevIngame(ClientId))
	{
		GameServer()->AlertOnSpecialInstagibConfigs(ClientId);
		GameServer()->ShowCurrentInstagibConfigsMotd(ClientId);
	}
}

// this method should be kept as slim as possible in insta core
// all logic should be moved to InstaCoreDisconnect
// so controllers inheriting can easier reimplement parts they want
void CGameControllerInstaCore::OnPlayerDisconnect(class CPlayer *pPlayer, const char *pReason)
{
	// ddnet.cpp start
	int ClientId = pPlayer->GetCid();
	bool WasModerator = pPlayer->m_Moderating && Server()->ClientIngame(ClientId);
	// ddnet.cpp end

	// we do NOT call the parent that is why we have to sync ddnet.cpp
	// IGameController::OnPlayerDisconnect(pPlayer, pReason);
	InstaCoreDisconnect(pPlayer, pReason);
	pPlayer->OnDisconnect();
	PrintDisconnect(pPlayer, pReason);

	// ddnet.cpp start
	if(!GameServer()->PlayerModerating() && WasModerator)
		GameServer()->SendChat(-1, TEAM_ALL, "Server kick/spec votes are no longer actively moderated.");

	if(g_Config.m_SvTeam != SV_TEAM_FORCED_SOLO)
		Teams().SetForceCharacterTeam(ClientId, TEAM_FLOCK);

	for(int Team = TEAM_FLOCK + 1; Team < TEAM_SUPER; Team++)
		if(Teams().IsInvited(Team, ClientId))
			Teams().SetClientInvited(Team, ClientId, false);
	// ddnet.cpp end
}

// Holds all core logic. Should not contain code that can be possibly unwanted
// by custom controllers inheriting.
// Code that other controllers might want to change or drop should go into
// extra methods such as PrintDisconnect
void CGameControllerInstaCore::InstaCoreDisconnect(CPlayer *pPlayer, const char *pReason)
{
	if(m_pDeadSpecController)
		m_pDeadSpecController->OnPlayerDisconnect(pPlayer);
	m_InvalidateConnectedIpsCache = true;

	if(pPlayer->m_pTrainSave)
	{
		delete pPlayer->m_pTrainSave;
		pPlayer->m_pTrainSave = nullptr;
	}

	while(true)
	{
		if(!g_Config.m_SvPunishFreezeDisconnect)
			break;

		CCharacter *pChr = pPlayer->GetCharacter();
		if(!pChr)
			break;
		if(!pChr->m_FreezeTime)
			break;

		const NETADDR *pAddr = Server()->ClientAddr(pPlayer->GetCid());
		m_vFrozenQuitters.emplace_back(*pAddr);

		// frozen quit punishment expires after 5 minutes
		// to avoid memory leaks
		m_ReleaseAllFrozenQuittersTick = Server()->Tick() + Server()->TickSpeed() * 300;
		break;
	}

	if(pPlayer->m_IpStorage.has_value() && !pPlayer->m_IpStorage.value().IsEmpty(Server()->Tick()))
	{
		const NETADDR *pAddr = Server()->ClientAddr(pPlayer->GetCid());
		CIpStorage *pStorage = GameServer()->m_IpStorageController.FindOrCreateEntry(pAddr, Server()->ClientName(pPlayer->GetCid()));
		pStorage->OnPlayerDisconnect(&pPlayer->m_IpStorage.value(), Server()->Tick());
	}

	if(GameState() != IGS_END_ROUND)
		SaveStatsOnDisconnect(pPlayer);

	char aBuf[512] = "Logged out of account (disconnect)";
	if(pReason && pReason[0])
		str_format(aBuf, sizeof(aBuf), "Logged out of account (disconnect (%s))", pReason);
	LogoutAccount(pPlayer, aBuf, true);
}

void CGameControllerInstaCore::PrintDisconnect(CPlayer *pPlayer, const char *pReason)
{
	int ClientId = pPlayer->GetCid();
	if(Server()->IsDebugDummy(ClientId))
		return;

	if(Server()->ClientIngame(ClientId))
	{
		char aBuf[512];
		if(pReason && *pReason)
			str_format(aBuf, sizeof(aBuf), "'%s' has left the game (%s)", Server()->ClientName(ClientId), pReason);
		else
			str_format(aBuf, sizeof(aBuf), "'%s' has left the game", Server()->ClientName(ClientId));
		if(!g_Config.m_SvTournamentJoinMsgs || pPlayer->GetTeam() != TEAM_SPECTATORS)
			GameServer()->SendChat(-1, TEAM_ALL, aBuf, -1, CGameContext::FLAG_SIX);
		else if(g_Config.m_SvTournamentJoinMsgs == 2)
			SendChatSpectators(aBuf, CGameContext::FLAG_SIX);

		str_format(aBuf, sizeof(aBuf), "leave player='%d:%s'", ClientId, Server()->ClientName(ClientId));
		GameServer()->Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "game", aBuf);
	}
}

void CGameControllerInstaCore::PrintConnect(CPlayer *pPlayer, const char *pName)
{
	int ClientId = pPlayer->GetCid();
	if(Server()->IsDebugDummy(ClientId))
		return;

	if(!Server()->ClientPrevIngame(ClientId))
	{
		char aBuf[512];
		// you could also use Server()->ClientName(ClientId)
		// instead of pName
		// but if accounts and locked names are enabled they might be different
		str_format(aBuf, sizeof(aBuf), "'%s' entered and joined the %s", pName, GetTeamName(pPlayer->GetTeam()));
		if(!g_Config.m_SvTournamentJoinMsgs || pPlayer->GetTeam() != TEAM_SPECTATORS)
			GameServer()->SendChat(-1, TEAM_ALL, aBuf, -1, CGameContext::FLAG_SIX);
		else if(g_Config.m_SvTournamentJoinMsgs == 2)
			SendChatSpectators(aBuf, CGameContext::FLAG_SIX);
	}
}

void CGameControllerInstaCore::PrintModWelcome(CPlayer *pPlayer)
{
	int ClientId = pPlayer->GetCid();
	GameServer()->SendChatTarget(ClientId, "DDNet-insta " DDNET_INSTA_VERSIONSTR " github.com/ddnet-insta/ddnet-insta");
	GameServer()->SendChatTarget(ClientId, "DDraceNetwork Mod. Version: " GAME_VERSION);
}

void CGameControllerInstaCore::FlagTick()
{
	if(GameServer()->m_World.m_ResetRequested || IsGamePaused())
		return;

	for(int FlagColor = 0; FlagColor < 2; FlagColor++)
	{
		CFlag *pFlag = m_apFlags[FlagColor];

		if(!pFlag)
			continue;

		//
		if(pFlag->GetCarrier())
		{
			// forbid holding flags in ddrace teams
			if(GameServer()->GetDDRaceTeam(pFlag->GetCarrier()->GetPlayer()->GetCid()))
			{
				GameServer()->CreateSoundGlobal(SOUND_CTF_DROP);
				GameServer()->SendGameMsg(protocol7::GAMEMSG_CTF_DROP, -1);
				pFlag->Drop();
				continue;
			}

			if(m_apFlags[FlagColor ^ 1] && m_apFlags[FlagColor ^ 1]->IsAtStand())
			{
				if(distance(pFlag->GetPos(), m_apFlags[FlagColor ^ 1]->GetPos()) < CFlag::ms_PhysSize + CCharacterCore::PhysicalSize())
				{
					// CAPTURE! \o/
					AddTeamscore(FlagColor ^ 1, 100);
					pFlag->GetCarrier()->GetPlayer()->AddScore(5);
					float Diff = Server()->Tick() - pFlag->GetGrabTick();

					char aBuf[64];
					str_format(aBuf, sizeof(aBuf), "flag_capture player='%d:%s' team=%d time=%.2f",
						pFlag->GetCarrier()->GetPlayer()->GetCid(),
						Server()->ClientName(pFlag->GetCarrier()->GetPlayer()->GetCid()),
						pFlag->GetCarrier()->GetPlayer()->GetTeam(),
						Diff / (float)Server()->TickSpeed());
					GameServer()->Console()->Print(IConsole::OUTPUT_LEVEL_DEBUG, "game", aBuf);

					float CaptureTime = Diff / (float)Server()->TickSpeed();
					if(CaptureTime <= 60)
						str_format(aBuf,
							sizeof(aBuf),
							"The %s flag was captured by '%s' (%d.%s%d seconds)", FlagColor ? "blue" : "red",
							Server()->ClientName(pFlag->GetCarrier()->GetPlayer()->GetCid()), (int)CaptureTime % 60, ((int)(CaptureTime * 100) % 100) < 10 ? "0" : "", (int)(CaptureTime * 100) % 100);
					else
						str_format(
							aBuf,
							sizeof(aBuf),
							"The %s flag was captured by '%s'", FlagColor ? "blue" : "red",
							Server()->ClientName(pFlag->GetCarrier()->GetPlayer()->GetCid()));
					for(auto &pPlayer : GameServer()->m_apPlayers)
					{
						if(!pPlayer)
							continue;
						if(Server()->IsSixup(pPlayer->GetCid()))
							continue;

						GameServer()->SendChatTarget(pPlayer->GetCid(), aBuf);
					}
					GameServer()->m_pController->OnFlagCapture(pFlag, Diff, Server()->Tick() - pFlag->GetGrabTick());
					GameServer()->SendGameMsg(protocol7::GAMEMSG_CTF_CAPTURE, FlagColor, pFlag->GetCarrier()->GetPlayer()->GetCid(), Diff, -1);
					GameServer()->CreateSoundGlobal(SOUND_CTF_CAPTURE);

					for(CFlag *pF : m_apFlags)
						pF->Reset();
				}
			}
		}
		else
		{
			CCharacter *apCloseCCharacters[MAX_CLIENTS];
			int Num = GameServer()->m_World.FindEntities(pFlag->GetPos(), CFlag::ms_PhysSize, (CEntity **)apCloseCCharacters, MAX_CLIENTS, CGameWorld::ENTTYPE_CHARACTER);
			for(int i = 0; i < Num; i++)
			{
				if(!apCloseCCharacters[i]->IsAlive() || apCloseCCharacters[i]->GetPlayer()->GetTeam() == TEAM_SPECTATORS || GameServer()->Collision()->IntersectLine(pFlag->GetPos(), apCloseCCharacters[i]->GetPos(), nullptr, nullptr))
					continue;

				// only allow flag grabs in team 0
				if(GameServer()->GetDDRaceTeam(apCloseCCharacters[i]->GetPlayer()->GetCid()))
					continue;

				// cooldown for recollect after dropping the flag
				if(pFlag->m_pLastCarrier == apCloseCCharacters[i] && (pFlag->m_DropTick + Server()->TickSpeed()) > Server()->Tick())
					continue;

				if(apCloseCCharacters[i]->GetPlayer()->GetTeam() == pFlag->GetTeam())
				{
					// return the flag
					if(!pFlag->IsAtStand())
					{
						CCharacter *pChr = apCloseCCharacters[i];
						pChr->GetPlayer()->IncrementScore();
						OnFlagReturn(pFlag, pChr->GetPlayer());
						pFlag->Reset();
					}
				}
				else
				{
					// take the flag
					if(pFlag->IsAtStand())
						AddTeamscore(FlagColor ^ 1, 1);

					pFlag->Grab(apCloseCCharacters[i]);
					pFlag->GetCarrier()->GetPlayer()->IncrementScore();
					break;
				}
			}
		}
	}
}

bool CGameControllerInstaCore::DropFlag(CCharacter *pChr)
{
	for(CFlag *pFlag : m_apFlags)
	{
		if(!pFlag)
			continue;
		if(pFlag->GetCarrier() != pChr)
			continue;

		GameServer()->CreateSoundGlobal(SOUND_CTF_DROP);
		GameServer()->SendGameMsg(protocol7::GAMEMSG_CTF_DROP, -1);

		vec2 Dir = vec2(5 * pChr->GetAimDir(), -5);
		pFlag->Drop(Dir);
		return true;
	}
	return false;
}

void CGameControllerInstaCore::OnFlagReturn(CFlag *pFlag, CPlayer *pPlayer)
{
	CGameControllerDDNet::OnFlagReturn(pFlag, pPlayer);

	if(pPlayer)
	{
		pPlayer->m_RoundStats.m_FlagReturns++;

		// flag returned by player
		log_info("game", "flag_return player='%d:%s' team=%d",
			pPlayer->GetCid(),
			Server()->ClientName(pPlayer->GetCid()),
			pPlayer->GetTeam());
	}
	else
	{
		// flag returned by timeout, out of world or kill tile
		log_info("game", "flag_return");
	}
	GameServer()->SendGameMsg(protocol7::GAMEMSG_CTF_RETURN, -1);
	GameServer()->CreateSoundGlobal(SOUND_CTF_RETURN);
}

void CGameControllerInstaCore::OnFlagGrab(CFlag *pFlag)
{
	if(!pFlag)
		return;
	if(!pFlag->GetCarrier())
		return;
	CPlayer *pPlayer = pFlag->GetCarrier()->GetPlayer();
	log_info("game", "flag_grab at_stand=%d player='%d:%s' team=%d",
		pFlag->IsAtStand(),
		pPlayer->GetCid(),
		Server()->ClientName(pFlag->GetCarrier()->GetPlayer()->GetCid()),
		pPlayer->GetTeam());
	if(!pFlag->IsAtStand())
		return;

	if(IsStatTrack())
		pPlayer->m_Stats.m_FlagGrabs++;

	GameServer()->SendGameMsg(protocol7::GAMEMSG_CTF_GRAB, pFlag->m_Team, -1);
}

void CGameControllerInstaCore::OnFlagCapture(CFlag *pFlag, float Time, int TimeTicks)
{
	CGameControllerDDNet::OnFlagCapture(pFlag, Time, TimeTicks);

	if(!pFlag)
		return;
	if(!pFlag->GetCarrier())
		return;

	CPlayer *pPlayer = pFlag->GetCarrier()->GetPlayer();
	int ClientId = pPlayer->GetCid();
	if(TimeTicks > 0)
	{
		// TODO: find a better way to check if there is a grenade or not
		bool Grenade = IsGrenadeGameType();

		char aTimestamp[TIMESTAMP_STR_LENGTH];
		str_timestamp_format(aTimestamp, sizeof(aTimestamp), TimestampFormat::SPACE); // 2019-04-02 19:41:58

		Db()->Stats()->SaveFastcap(ClientId, TimeTicks, aTimestamp, Grenade, IsStatTrack());
	}

	if(IsStatTrack())
		pPlayer->m_Stats.m_FlagCaptures++;
}

int CGameControllerInstaCore::CreateTee(const char *pName)
{
	int ClientId = Server()->CreateTee(pName);
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return -1;
	CPlayer *pPlayer = GameServer()->m_apPlayers[ClientId];
	if(!pPlayer)
		return -1;

	pPlayer->SetAfk(false);
	return ClientId;
}

void CGameControllerInstaCore::DropTee(int ClientId)
{
	Server()->DropTee(ClientId);
}

void CGameControllerInstaCore::OnCharacterSpawn(class CCharacter *pChr)
{
	CPlayer *pPlayer = pChr->GetPlayer();
	pChr->m_IsGodmode = false;

	pChr->SetTeams(&Teams());
	Teams().OnCharacterSpawn(pPlayer->GetCid());

	// default health
	pChr->IncreaseHealth(10);

	pPlayer->UpdateLastToucher(-1, -1);

	if(g_Config.m_SvFreezeOnSpawn)
		pPlayer->FreezeOnSpawn(g_Config.m_SvFreezeOnSpawn);

	if(pPlayer->m_IpStorage.has_value() && pPlayer->m_IpStorage.value().DeepUntilTick() > Server()->Tick())
	{
		pChr->SetDeepFrozen(true);
	}
	else if(pPlayer->m_FreezeOnSpawn.has_value())
	{
		const CFreezeOnSpawn *pFreeze = &pPlayer->m_FreezeOnSpawn.value();
		pChr->Freeze(pFreeze->Seconds());
		if(pFreeze->PublicChatMessage()[0])
			SendChat(-1, TEAM_ALL, pFreeze->PublicChatMessage());
		if(pFreeze->DirectChatMessage()[0])
			SendChatTarget(pPlayer->GetCid(), pFreeze->DirectChatMessage());
		pPlayer->m_FreezeOnSpawn = std::nullopt;
	}
}

int CGameControllerInstaCore::OnCharacterDeath(class CCharacter *pVictim, class CPlayer *pKiller, int Weapon)
{
	CGameControllerDDNet::OnCharacterDeath(pVictim, pKiller, Weapon);

	CPlayer *pPlayer = pVictim->GetPlayer();
	if(pPlayer && pPlayer->m_pTrainSave)
	{
		pPlayer->m_DeathsPerSeconds++;
		if(g_Config.m_SvDeathrateThreshold > 0 && pPlayer->m_DeathsPerSeconds > g_Config.m_SvDeathrateThreshold)
		{
			log_info("game", "High death rate: %d/sec, id: %d, limit: %d", pPlayer->m_DeathsPerSeconds, pPlayer->GetCid(), g_Config.m_SvDeathrateThreshold);
			delete pPlayer->m_pTrainSave;
			pPlayer->m_pTrainSave = nullptr;
		}
	}

	if(pPlayer && pPlayer->HasRainbow())
		pPlayer->Rainbow(false);

	// this is the vanilla base default respawn delay
	// it can not be configured
	// but it will overwritten by configurable delays in almost all cases
	// so this only a fallback
	int DelayInMs = 500;

	if(Weapon == WEAPON_SELF)
		DelayInMs = g_Config.m_SvSelfKillRespawnDelayMs;
	else if(Weapon == WEAPON_WORLD)
		DelayInMs = g_Config.m_SvWorldKillRespawnDelayMs;
	else if(Weapon == WEAPON_GAME)
		DelayInMs = g_Config.m_SvGameKillRespawnDelayMs;
	else if(pKiller && pVictim->GetPlayer() != pKiller)
		DelayInMs = g_Config.m_SvEnemyKillRespawnDelayMs;
	else if(pKiller && pVictim->GetPlayer() == pKiller)
		DelayInMs = g_Config.m_SvSelfDamageRespawnDelayMs;

	int DelayInTicks = (int)(Server()->TickSpeed() * ((float)DelayInMs / 1000.0f));
	pVictim->GetPlayer()->m_RespawnTick = Server()->Tick() + DelayInTicks;
	return 0;
}

void CGameControllerInstaCore::Tick()
{
	// handle game states
	if(m_GameState != IGS_GAME_RUNNING)
	{
		if(m_GameStateTimer > 0)
		{
			--m_GameStateTimer;

			// 0.6 can do warmup timers (world unpaused incoming reload)
			// but no game countdown timers (world paused incoming unpause)
			if(m_GameState == IGS_START_COUNTDOWN_ROUND_START || m_GameState == IGS_START_COUNTDOWN_UNPAUSE)
			{
				static int s_LastSecs = -1;
				int Secs = (m_GameStateTimer / Server()->TickSpeed()) + 1;
				if(s_LastSecs != Secs)
				{
					s_LastSecs = Secs;
					if(Secs == 1)
					{
						if(m_GameState == IGS_START_COUNTDOWN_UNPAUSE)
							log_info("ddnet-insta", "resuming game.");
						GameServer()->SendBroadcastSix("", false);
					}
					else
					{
						char aBuf[512];
						str_format(aBuf, sizeof(aBuf), "Game starts in: %d", Secs);
						GameServer()->SendBroadcastSix(aBuf, false);
					}
				}
			}
		}

		if(m_GameStateTimer == 0)
		{
			// timer fires
			switch(m_GameState)
			{
			case IGS_WARMUP_USER:
				// end warmup
				SetGameState(IGS_WARMUP_USER, 0);
				break;
			case IGS_START_COUNTDOWN_ROUND_START:
			case IGS_START_COUNTDOWN_UNPAUSE:
				// unpause the game
				SetGameState(IGS_GAME_RUNNING);
				break;
			case IGS_GAME_PAUSED:
				// end pause
				SetGameState(IGS_GAME_PAUSED, 0);
				break;
			case IGS_END_ROUND:
				StartRound();
				break;
			case IGS_WARMUP_GAME:
			case IGS_GAME_RUNNING:
				// not effected
				break;
			}
		}
		else
		{
			// timer still running
			switch(m_GameState)
			{
			case IGS_WARMUP_USER:
				// check if player ready mode was disabled and it waits that all players are ready -> end warmup
				if(!Config()->m_SvPlayerReadyMode && m_GameStateTimer == TIMER_INFINITE)
					SetGameState(IGS_WARMUP_USER, 0);
				break;
			case IGS_START_COUNTDOWN_ROUND_START:
			case IGS_START_COUNTDOWN_UNPAUSE:
			case IGS_GAME_PAUSED:
				// freeze the game
				++m_RoundStartTick;
				++m_GameStartTick;
				break;
			case IGS_WARMUP_GAME:
			case IGS_GAME_RUNNING:
			case IGS_END_ROUND:
				// not effected
				break;
			}
		}
	}

	CGameControllerDDNet::Tick();
	GameServer()->m_IpStorageController.OnTick(Server()->Tick());

	if(g_Config.m_SvPublishLiveStats && m_StatsPublishRequested)
	{
		int Seconds = (Server()->Tick() - m_LastStatsPublishTick) / Server()->TickSpeed();
		// a bit of ratelimiting to not resend too often
		// stats could change multiple times per tick
		// and the publish can build a big json that
		// gets sent over the network
		if(Seconds > g_Config.m_SvLiveStatsInterval)
		{
			PublishRoundEndStats(false);
			m_StatsPublishRequested = false;
		}
	}

	if(m_TicksUntilShutdown)
	{
		m_TicksUntilShutdown--;
		if(m_TicksUntilShutdown < 1)
		{
			Server()->ShutdownServer();
		}
	}

	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		OnPlayerTick(pPlayer);

		if(!pPlayer->GetCharacter())
			continue;

		OnCharacterTick(pPlayer->GetCharacter());

		// ratelimit the 0.7 stuff because it requires net messages
		if(Server()->Tick() % 4 == 0)
		{
			if(pPlayer->m_SkinInfoManager.NeedsNetMessage7())
			{
				pPlayer->m_SkinInfoManager.OnSendNetMessage7();
				CTeeInfo TeeInfo = pPlayer->m_SkinInfoManager.TeeInfo();
				protocol7::CNetMsg_Sv_SkinChange Msg;
				Msg.m_ClientId = pPlayer->GetCid();
				for(int p = 0; p < protocol7::NUM_SKINPARTS; p++)
				{
					Msg.m_apSkinPartNames[p] = TeeInfo.m_aaSkinPartNames[p];
					Msg.m_aSkinPartColors[p] = TeeInfo.m_aSkinPartColors[p];
					Msg.m_aUseCustomColors[p] = TeeInfo.m_aUseCustomColors[p];
				}
				bool NetworkClip = pPlayer->HasRainbow();
				SendSkinChangeToAllSixup(&Msg, pPlayer, NetworkClip);
			}
		}
	}

	if(g_Config.m_SvAnticamper && !IsGamePaused())
		Anticamper();

	if(m_ReleaseAllFrozenQuittersTick < Server()->Tick() && !m_vFrozenQuitters.empty())
	{
		log_info("ddnet-insta", "all freeze quitter punishments expired. cleaning up ...");
		m_vFrozenQuitters.clear();
	}

	// holy fuck c++
	// iterates all pending rcon cmd sql worker thread results
	// should be max one per player and all completed ones get processed
	// here and then deleted from the vector
	GameServer()->m_vAccountRconCmdQueryResults.erase(
		std::remove_if(
			GameServer()->m_vAccountRconCmdQueryResults.begin(),
			GameServer()->m_vAccountRconCmdQueryResults.end(),
			[this](std::shared_ptr<CAccountRconCmdResult> pResult) {
				// this should not be null ever anyways?
				if(!pResult)
					return true;
				if(!pResult->m_Completed)
					return false;

				ProcessAccountRconCmdResult(*pResult);
				pResult = nullptr;
				return true;
			}),
		GameServer()->m_vAccountRconCmdQueryResults.end());

	// only check expires every second not every tick
	// to avoid wasting clock cycles
	if(Server()->Tick() % Server()->TickSpeed() == 0)
		CIpRatelimit::CheckExpireTick(m_vIpRatelimits, Server()->Tick());
}

bool CGameControllerInstaCore::OnVoteNetMessage(const CNetMsg_Cl_Vote *pMsg, int ClientId)
{
	CPlayer *pPlayer = GetPlayerOrNullptr(ClientId);
	if(!pPlayer)
		return false;

	if(pPlayer->GetTeam() == TEAM_SPECTATORS && !g_Config.m_SvSpectatorVotes)
	{
		// SendChatTarget(ClientId, "Spectators aren't allowed to vote.");
		return true;
	}

	CCharacter *pChr = pPlayer->GetCharacter();

	if(pChr)
	{
		/// 1 is vote yes
		if(g_Config.m_SvDropFlagOnVote && pMsg->m_Vote == 1)
		{
			// we intentionally do not return true in this case
			// so the flag can be dropped
			// and the vote still gets picked up at the same time
			DropFlag(pChr);
		}
	}

	return false;
}

// called before spam protection on client
// return true to consume the event and not run the base controller code
bool CGameControllerInstaCore::OnSetTeamNetMessage(const CNetMsg_Cl_SetTeam *pMsg, int ClientId)
{
	CPlayer *pPlayer = GameServer()->m_apPlayers[ClientId];
	if(!pPlayer)
		return false;
	if(pPlayer->GetTeam() == pMsg->m_Team)
		return false;
	// https://github.com/ddnet-insta/ddnet-insta/issues/640
	// could also make the assert in ddnet-insta less strict
	// or print a error message here
	// but i think this is fine
	// problem is that pMsg->m_Team is unsanitized user input
	// and we want to call GetTeamName() in a bunch of places
	// which would hit an assert
	if(!IsValidTeam(pMsg->m_Team))
		return false;

	int Team = pMsg->m_Team;
	char aReason[512] = "";

	EAllowed TeamChangeAllowed = CanUserJoinTeam(pPlayer, Team, aReason, sizeof(aReason));
	if(TeamChangeAllowed != EAllowed::YES)
	{
		if(aReason[0])
			SendChatTarget(ClientId, aReason);

		if(TeamChangeAllowed != EAllowed::LATER)
			return true;

		// If the server already requested a forced move
		// we do not also queue a user request at the same time.
		// Because I feel like this will have some complicated edge cases.
		if(pPlayer->m_ForceTeam.m_Tick)
			return true;

		if(pPlayer->m_RequestedTeam.has_value())
		{
			pPlayer->m_RequestedTeam = std::nullopt;
			SendChatTarget(ClientId, "Team change request aborted.");
		}
		else
		{
			pPlayer->m_RequestedTeam = {
				.m_Team = Team};
			char aBuf[512];
			str_format(aBuf, sizeof(aBuf), "You will join %s once it is possible.", GetTeamName(Team));
			SendChatTarget(ClientId, aBuf);
		}
		return true;
	}

	if(IsDeadSpecGameType())
		if(m_pDeadSpecController && m_pDeadSpecController->OnSetTeamNetMessage(pMsg, ClientId))
			return true;

	// user joins the spectators while allow spec is on
	// we have to mark him as fake dead spec
	if(Server()->IsSixup(ClientId) && g_Config.m_SvSpectatorVotes && g_Config.m_SvSpectatorVotesSixup && !pPlayer->m_IsFakeDeadSpec)
	{
		if(Team == TEAM_SPECTATORS)
		{
			pPlayer->m_IsFakeDeadSpec = true;
			return false;
		}
	}

	if(Server()->IsSixup(ClientId) && g_Config.m_SvSpectatorVotes && pPlayer->m_IsFakeDeadSpec)
	{
		if(Team != TEAM_SPECTATORS)
		{
			// This should be in all cases coming from the hacked recursion branch below
			//
			// the 0.7 client should think it is in game
			// so it should never display a join game button
			// only a join spectators button
			return false;
		}

		pPlayer->m_IsFakeDeadSpec = false;

		// hijack and drop
		// and then call it again
		// as a hack to edit the team
		CNetMsg_Cl_SetTeam Msg;
		Msg.m_Team = TEAM_RED;
		GameServer()->OnSetTeamNetMessage(&Msg, ClientId);
		return true;
	}
	return false;
}

void CGameControllerInstaCore::DoTeamChange(CPlayer *pPlayer, int Team, bool DoChatMsg)
{
	if(!IsValidTeam(Team))
		return;

	// has to be saved for later
	// because the set team operation kills the character
	// and then we lose the team information
	int DDRaceTeam = GameServer()->GetDDRaceTeam(pPlayer->GetCid());

	if(Team == pPlayer->GetTeam())
		return;

	int OldTeam = pPlayer->GetTeam(); // ddnet-insta
	pPlayer->SetTeamSpoofed(Team, DoChatMsg);
	int ClientId = pPlayer->GetCid();

	char aBuf[128];
	if(DoChatMsg)
	{
		str_format(aBuf, sizeof(aBuf), "'%s' joined the %s", Server()->ClientName(ClientId), GameServer()->m_pController->GetTeamName(Team));
		GameServer()->SendChat(-1, TEAM_ALL, aBuf, -1, CGameContext::FLAG_SIX);
	}

	str_format(aBuf, sizeof(aBuf), "team_join player='%d:%s' m_Team=%d", ClientId, Server()->ClientName(ClientId), Team);
	GameServer()->Console()->Print(IConsole::OUTPUT_LEVEL_DEBUG, "game", aBuf);

	if(IsDeadSpecGameType() && m_pDeadSpecController)
		m_pDeadSpecController->DoTeamChange(pPlayer, Team, DoChatMsg);

	// OnPlayerInfoChange(pPlayer);

	// ddnet-insta

	// https://github.com/ddnet-insta/ddnet-insta/issues/388
	// makes sure changing team during a fng sacrifice does not give the
	// player a wrong shire punishment
	//
	// also invalidates block or fly kills when the killer joined spectators between starting the kill (hooking, shooting)
	// and the actual death of the victim
	pPlayer->ResetOwnLastTouchOnAllOtherPlayers();

	if(OldTeam == TEAM_SPECTATORS)
	{
		GameServer()->AlertOnSpecialInstagibConfigs(pPlayer->GetCid());
		GameServer()->ShowCurrentInstagibConfigsMotd(pPlayer->GetCid());
	}

	// update effected game settings
	if(OldTeam != TEAM_SPECTATORS)
	{
		if(DDRaceTeam == 0)
			--m_aTeamSize[OldTeam];
		m_UnbalancedTick = TBALANCE_CHECK;
	}
	if(Team != TEAM_SPECTATORS)
	{
		if(DDRaceTeam == 0)
			++m_aTeamSize[Team];
		m_UnbalancedTick = TBALANCE_CHECK;
		// if(m_GameState == IGS_WARMUP_GAME && HasEnoughPlayers())
		// 	SetGameState(IGS_WARMUP_GAME, 0);
		// pPlayer->m_IsReadyToPlay = !IsPlayerReadyMode();
		// if(m_GameFlags&GAMEFLAG_SURVIVAL)
		// 	pPlayer->m_RespawnDisabled = GetStartRespawnState();
	}
}

bool CGameControllerInstaCore::OnKillNetMessage(int ClientId)
{
	CPlayer *pPlayer = GetPlayerOrNullptr(ClientId);
	if(!pPlayer)
		return false;

	if(DoSomethingElseInsteadOfSelfkill(pPlayer))
		return true;

	char aReason[512] = "";
	if(!CanSelfkill(pPlayer, aReason, sizeof(aReason)))
	{
		if(aReason[0])
			SendChatTarget(ClientId, aReason);
		return true;
	}

	return false;
}

bool CGameControllerInstaCore::CanSelfkillWhileFrozen(CPlayer *pPlayer)
{
	return IsDDRaceGameType();
}

bool CGameControllerInstaCore::CanSelfkill(CPlayer *pPlayer, char *pErrorReason, int ErrorReasonSize)
{
	CCharacter *pChr = pPlayer->GetCharacter();
	bool IsFrozen = pChr && pChr->m_FreezeTime;

	if(!g_Config.m_SvAllowSelfkill)
	{
		if(pErrorReason)
			str_copy(pErrorReason, "Self kill is disabled", ErrorReasonSize);
		return false;
	}

	if(IsFrozen && !CanSelfkillWhileFrozen(pPlayer))
	{
		if(pErrorReason)
			str_copy(pErrorReason, "You can't kill while being frozen", ErrorReasonSize);
		return false;
	}

	return true;
}

bool CGameControllerInstaCore::DoSomethingElseInsteadOfSelfkill(CPlayer *pPlayer)
{
	if(g_Config.m_SvDropFlagOnSelfkill)
	{
		CCharacter *pChr = pPlayer->GetCharacter();
		if(pChr && DropFlag(pChr))
			return true;
	}
	return false;
}

EAllowed CGameControllerInstaCore::CanUserJoinTeam(class CPlayer *pPlayer, int Team, char *pErrorReason, int ErrorReasonSize)
{
	CCharacter *pChr = pPlayer->GetCharacter();
	bool IsFrozen = pChr && pChr->m_FreezeTime;

	if(IsFrozen && !CanUserJoinTeamWhileFrozen(pPlayer, Team))
	{
		if(pErrorReason)
			str_format(pErrorReason, ErrorReasonSize, "You can't join %s while being frozen", GetTeamName(Team));
		return EAllowed::LATER;
	}

	if(!g_Config.m_SvAllowTeamChange)
	{
		if(pErrorReason)
			str_copy(pErrorReason, "Changing teams is currently disabled.", ErrorReasonSize);
		return EAllowed::NO;
	}

	if(IsGamePaused() && !g_Config.m_SvAllowTeamChangeDuringPause)
	{
		if(pErrorReason)
			str_copy(pErrorReason, "Changing teams while the game is paused is currently disabled.", ErrorReasonSize);
		return EAllowed::NO;
	}

	return EAllowed::YES;
}

int CGameControllerInstaCore::GetPlayerTeam(class CPlayer *pPlayer, bool Sixup)
{
	if(g_Config.m_SvTournament)
		return IGameController::GetPlayerTeam(pPlayer, Sixup);

	// hack to let 0.7 players vote as spectators
	if(g_Config.m_SvSpectatorVotes && g_Config.m_SvSpectatorVotesSixup && Sixup && pPlayer->GetTeam() == TEAM_SPECTATORS)
	{
		return TEAM_GAME;
	}

	// spoof fake in game team
	// to get dead spec tees for 0.7 connections
	// https://github.com/ddnet-insta/ddnet-insta/issues/596
	if(Sixup && pPlayer->m_IsDead && IsDeadSpecGameType())
		return TEAM_GAME;

	return IGameController::GetPlayerTeam(pPlayer, Sixup);
}

int CGameControllerInstaCore::GetAutoTeam(int NotThisId)
{
	if(Config()->m_SvTournamentMode)
		return TEAM_SPECTATORS;

	// determine new team
	int Team = TEAM_RED;
	if(IsTeamPlay())
	{
#ifdef CONF_DEBUG
		if(!Config()->m_DbgStress) // this will force the auto balancer to work overtime aswell
#endif
			Team = m_aTeamSize[TEAM_RED] > m_aTeamSize[TEAM_BLUE] ? TEAM_BLUE : TEAM_RED;
	}

	char aUnusedError[512] = "";
	if(!CanJoinTeam(Team, NotThisId, aUnusedError, sizeof(aUnusedError)))
		return TEAM_SPECTATORS;

	// TODO: wtf is this? is this correct? add a comment explaining this
	//       looks like a bad design. GetAutoTeam ideally would be pure
	//       and should not alter state.
	if(GameServer()->GetDDRaceTeam(NotThisId) == 0)
		++m_aTeamSize[Team];

	return Team;
}

bool CGameControllerInstaCore::CanJoinTeam(int Team, int NotThisId, char *pErrorReason, int ErrorReasonSize)
{
	// WARNING: this value is expected to be null when we pick a team to auto join
	//          when the player connects to the server
	//          do not skip the logic in that case we still need to apply correct team selection
	const CPlayer *pPlayerOrNullptr = GetPlayerOrNullptr(NotThisId);
	if(pPlayerOrNullptr && pPlayerOrNullptr->IsPaused())
	{
		if(pErrorReason)
			str_copy(pErrorReason, "Use /pause first then you can kill", ErrorReasonSize);
		return false;
	}

	// zCatch or bomb
	if(IsDeadSpecGameType())
	{
		if(Team != TEAM_SPECTATORS)
		{
			if(pPlayerOrNullptr && pPlayerOrNullptr->m_IsDead)
			{
				// This error message is unlikely to be shown
				// it should instead queue a team change and show this:
				//
				//  "You will join the spectators once the round ends"
				//
				// Still cute to have a message here to know why we cant switch teams now
				if(pErrorReason)
					str_copy(pErrorReason, "Dead players can not join the game", ErrorReasonSize);
				return false;
			}

			if(!CanStillJoinDeadSpecGame(pPlayerOrNullptr, pErrorReason, ErrorReasonSize))
				return false;
		}
	}

	if(Team == TEAM_SPECTATORS || (pPlayerOrNullptr && pPlayerOrNullptr->GetTeam() != TEAM_SPECTATORS))
		return true;

	if(!FreeInGameSlots())
	{
		if(pErrorReason)
			str_format(pErrorReason, ErrorReasonSize, "Only %d active players are allowed", Server()->MaxClients() - g_Config.m_SvSpectatorSlots);
		return false;
	}

	return true;
}

bool CGameControllerInstaCore::IsValidTeam(int Team)
{
	if(IsTeamPlay())
	{
		if(Team == TEAM_RED)
			return true;
		if(Team == TEAM_BLUE)
			return true;
	}
	return IGameController::IsValidTeam(Team);
}

const char *CGameControllerInstaCore::GetTeamName(int Team)
{
	if(IsTeamPlay())
	{
		if(Team == TEAM_RED)
			return "red team";
		if(Team == TEAM_BLUE)
			return "blue team";
	}

	return IGameController::GetTeamName(Team);
}

bool CGameControllerInstaCore::CanSpawn(int Team, vec2 *pOutPos, int DDTeam)
{
	// spectators can't spawn
	if(Team == TEAM_SPECTATORS)
		return false;

	CSpawnEval Eval;
	if(IsTeamPlay()) // ddnet-insta
	{
		Eval.m_FriendlyTeam = Team;

		// first try own team spawn, then normal spawn and then enemy
		EvaluateSpawnType(&Eval, (ESpawnType)(1 + (Team & 1)), DDTeam);
		if(!Eval.m_Got)
		{
			EvaluateSpawnType(&Eval, SPAWNTYPE_DEFAULT, DDTeam);
			if(!Eval.m_Got)
				EvaluateSpawnType(&Eval, (ESpawnType)(1 + ((Team + 1) & 1)), DDTeam);
		}
	}
	else
	{
		EvaluateSpawnType(&Eval, SPAWNTYPE_DEFAULT, DDTeam);
		EvaluateSpawnType(&Eval, SPAWNTYPE_RED, DDTeam);
		EvaluateSpawnType(&Eval, SPAWNTYPE_BLUE, DDTeam);
	}

	*pOutPos = Eval.m_Pos;
	return Eval.m_Got;
}

void CGameControllerInstaCore::SendDeathInfoMessage(CCharacter *pVictim, int Killer, int Weapon, int ModeSpecial)
{
	// we can not send arbitrary values as weapon
	// otherwise the client drops it
	// maybe one day we could get some client support from ddnet or
	// https://github.com/ddnet-community/community-protocol
	// and send the special weapons to custom clients that support it
	// so they can render a nice icon in the kill feed
	if(Weapon == WEAPON_HOOK)
		Weapon = WEAPON_GAME;
	if(Weapon == WEAPON_BOMB)
		Weapon = WEAPON_GAME;

	CGameControllerDDNet::SendDeathInfoMessage(pVictim, Killer, Weapon, ModeSpecial);
}

bool CGameControllerInstaCore::OnSkinChange7(protocol7::CNetMsg_Cl_SkinChange *pMsg, int ClientId)
{
	CPlayer *pPlayer = GameServer()->m_apPlayers[ClientId];

	// parse 0.7 info
	CTeeInfo TeeInfo = CTeeInfo(pMsg->m_apSkinPartNames, pMsg->m_aUseCustomColors, pMsg->m_aSkinPartColors);
	TeeInfo.FromSixup();

	// store user request
	pPlayer->m_SkinInfoManager.SetUserChoice(TeeInfo);

	// enforce server set info
	pPlayer->SetTeeInfos(pPlayer->m_SkinInfoManager.TeeInfo());

	GameServer()->SendSkinChange7(ClientId);
	return true;
}

void CGameControllerInstaCore::OnClientDataPersist(CPlayer *pPlayer, CGameContext::CPersistentClientData *pData)
{
	str_copy(pData->m_Insta.m_aGameType, m_pGameType);
	pData->m_Insta.m_Addr = *Server()->ClientAddr(pPlayer->GetCid());
	pData->m_Insta.m_SessionStats = pPlayer->m_SessionStats;
	pData->m_Insta.m_SessionStats.Merge(&pPlayer->m_Stats);
	pData->m_Insta.m_Account = pPlayer->m_Account;
	pData->m_Insta.m_FirstJoinTime = pPlayer->m_FirstJoinTime;
	pData->m_Insta.m_DisplayName = pPlayer->m_DisplayName;
}

void CGameControllerInstaCore::OnClientDataRestore(CPlayer *pPlayer, const CGameContext::CPersistentClientData *pData)
{
	// we can not load any data if the previous controller was pure ddnet which
	// persisted no data at all
	//
	// https://github.com/ddnet-insta/ddnet-insta/issues/669
	if(pData->m_Insta.m_aGameType[0] == '\0')
		return;
	if(str_comp(pData->m_Insta.m_aGameType, m_pGameType))
	{
		// instead of doing a useless warning log that will never be printed here
		// we can try to whitelist compatible gametypes somehow
		// so that adding a new gametype will always print this
		//
		// but also that is a bit weird. Actually this should be printed
		// as soon as the controller did override the persist or restore method.
		// Not sure if that is technically possible.
		if(g_Config.m_Debug)
		{
			log_warn(
				"ddnet-insta",
				"warning data persisted by '%s' is now loaded by '%s'",
				pData->m_Insta.m_aGameType,
				m_pGameType);
		}
	}
	// https://github.com/ddnet-insta/ddnet-insta/issues/192
	// https://github.com/ddnet-insta/ddnet-insta/pull/264#issuecomment-2647909642
	//
	// the correctness of loading the matching data for the correct player is
	// a upstream responsibility not ours. But ddnet does not store critical data there.
	// We do! This could mess with stats and even with account security if it breaks.
	// So in that edge case even if caused upstream we want to be alerted here.
	//
	// Initially I tried to use unique client ids but they get reset on reload so they do not match.
	// I did notice that ip and port is not supposed to change during a reload.
	// I hope this ip check would not be affected by the potential bug. Ideally this would be
	// checked a bit later than on load to make sure there is no order issue on the call site in the server
	// which would still leave old persistent data together with a wrong address when the load happens.
	bool SameAddr = net_addr_comp(&pData->m_Insta.m_Addr, Server()->ClientAddr(pPlayer->GetCid())) == 0;
	if(!SameAddr)
	{
		char aExpectedAddr[512];
		net_addr_str(&pData->m_Insta.m_Addr, aExpectedAddr, sizeof(aExpectedAddr), true);
		dbg_assert_failed(
			"player with ip %s tried to load persistent data for ip %s",
			Server()->ClientAddrString(pPlayer->GetCid(), true),
			aExpectedAddr);
	}

	pPlayer->m_SessionStats = pData->m_Insta.m_SessionStats;
	pPlayer->m_Account = pData->m_Insta.m_Account;
	pPlayer->m_FirstJoinTime = pData->m_Insta.m_FirstJoinTime;
	pPlayer->m_DisplayName = pData->m_Insta.m_DisplayName;
}

void CGameControllerInstaCore::OnDataPersist(CGameContext::CPersistentData *pData)
{
	str_copy(pData->m_Insta.m_aGameType, GameServer()->m_aGameType);
}

void CGameControllerInstaCore::OnDataRestore(const CGameContext::CPersistentData *pData)
{
	// we can not load any data if the previous controller was pure ddnet which
	// persisted no data at all
	//
	// https://github.com/ddnet-insta/ddnet-insta/issues/669
	if(pData->m_Insta.m_aGameType[0] == '\0')
		return;
	if(str_comp(pData->m_Insta.m_aGameType, m_pGameType))
	{
		// instead of doing a useless warning log that will never be printed here
		// we can try to whitelist compatible gametypes somehow
		// so that adding a new gametype will always print this
		//
		// but also that is a bit weird. Actually this should be printed
		// as soon as the controller did override the persist or restore method.
		// Not sure if that is technically possible.
		if(g_Config.m_Debug)
		{
			log_warn(
				"ddnet-insta",
				"warning data persisted by '%s' is now loaded by '%s'",
				pData->m_Insta.m_aGameType,
				m_pGameType);
		}
	}

	str_copy(GameServer()->m_aGameType, pData->m_Insta.m_aGameType);
}

// called on round init and on join
void CGameControllerInstaCore::RoundInitPlayer(CPlayer *pPlayer)
{
	pPlayer->m_IsDead = false;
	pPlayer->m_KillerId = -1;
	ResetPlayerScore(pPlayer);
}

// this is only called once on connect
// NOT ON ROUND END
void CGameControllerInstaCore::InitPlayer(CPlayer *pPlayer)
{
	pPlayer->m_Spree = 0;
	pPlayer->m_UntrackedSpree = 0;
	pPlayer->ResetStats();
	pPlayer->m_SavedStats.Reset();

	pPlayer->m_IsReadyToPlay = !GameServer()->m_pController->IsPlayerReadyMode();
	pPlayer->m_DeadSpecMode = false;
	pPlayer->m_GameStateBroadcast = false;
	pPlayer->m_DisplayScore = GameServer()->m_DisplayScore;
	pPlayer->m_JoinTime = time_get();

	pPlayer->m_DeathsPerSeconds = 0;
	pPlayer->m_pTrainSave = nullptr;

	// might be loaded from persistent data on map change
	if(!pPlayer->m_FirstJoinTime)
		pPlayer->m_FirstJoinTime = time_get();

	RoundInitPlayer(pPlayer);
}

void CGameControllerInstaCore::Snap(int SnappingClient)
{
	CGameControllerDDNet::Snap(SnappingClient);

	// it is a bit of a mess that 0.6 has both teamscore
	// and flag carriers in one object
	// so the only way to have consistent 0.6 and 0.7 behavior is to
	// regress 0.7 to also send teamscore together with the flag carriers
	// even if it could split it
	//
	// But that is fine. We could also not check teamplay or gameflag_flags at all
	// both the 0.6 and 0.7 client handle receiving these snap objects well.
	// Even if the gametype is dm it would just ignore the teamscore.
	// I still decided to require either teamplay or gameflag_flags
	// to have a bit smaller snap size in modes that do not use either of the two.
	if(IsTeamPlay() || (m_GameFlags & GAMEFLAG_FLAGS))
	{
		if(Server()->IsSixup(SnappingClient))
		{
			protocol7::CNetObj_GameDataFlag GameData = {};
			GameData.m_FlagCarrierRed = SnapFlagCarrierRed(SnappingClient);
			GameData.m_FlagCarrierBlue = SnapFlagCarrierBlue(SnappingClient);
			Server()->SnapNewItem(0, GameData);

			protocol7::CNetObj_GameDataTeam GameDataTeam = {};
			GameDataTeam.m_TeamscoreRed = SnapTeamscoreRed(SnappingClient);
			GameDataTeam.m_TeamscoreBlue = SnapTeamscoreBlue(SnappingClient);
			Server()->SnapNewItem(0, GameDataTeam);
		}
		else
		{
			CNetObj_GameData GameData = {};
			GameData.m_FlagCarrierRed = SnapFlagCarrierRed(SnappingClient);
			GameData.m_FlagCarrierBlue = SnapFlagCarrierBlue(SnappingClient);
			GameData.m_TeamscoreRed = SnapTeamscoreRed(SnappingClient);
			GameData.m_TeamscoreBlue = SnapTeamscoreBlue(SnappingClient);
			Server()->SnapNewItem(0, GameData);
		}
	}
}

void CGameControllerInstaCore::SnapGameInfoEx(int SnappingClient, CNetObj_GameInfoEx *pGameInfoEx)
{
	pGameInfoEx->m_Flags = SnapGameInfoExFlags(SnappingClient, pGameInfoEx->m_Flags);
	pGameInfoEx->m_Flags2 = SnapGameInfoExFlags2(SnappingClient, pGameInfoEx->m_Flags2);
}

void CGameControllerInstaCore::SnapGameData7(int SnappingClient, protocol7::CNetObj_GameData *pGameData)
{
	switch(m_GameState)
	{
	case IGS_WARMUP_GAME:
	case IGS_WARMUP_USER:
		pGameData->m_GameStateFlags |= protocol7::GAMESTATEFLAG_WARMUP;
		if(m_GameStateTimer != TIMER_INFINITE)
			pGameData->m_GameStateEndTick = Server()->Tick() + m_GameStateTimer;
		break;
	case IGS_START_COUNTDOWN_ROUND_START:
	case IGS_START_COUNTDOWN_UNPAUSE:
		pGameData->m_GameStateFlags |= protocol7::GAMESTATEFLAG_STARTCOUNTDOWN | protocol7::GAMESTATEFLAG_PAUSED;
		if(m_GameStateTimer != TIMER_INFINITE)
			pGameData->m_GameStateEndTick = Server()->Tick() + m_GameStateTimer;
		break;
	case IGS_GAME_PAUSED:
		pGameData->m_GameStateFlags |= protocol7::GAMESTATEFLAG_PAUSED;
		if(m_GameStateTimer != TIMER_INFINITE)
			pGameData->m_GameStateEndTick = Server()->Tick() + m_GameStateTimer;
		break;
	case IGS_END_ROUND:
		pGameData->m_GameStateFlags = pGameData->m_GameStateFlags & ~protocol7::GAMESTATEFLAG_PAUSED; // clear pause
		// pGameData->m_GameStateFlags |= protocol7::GAMESTATEFLAG_ROUNDOVER;
		pGameData->m_GameStateFlags |= protocol7::GAMESTATEFLAG_GAMEOVER;
		pGameData->m_GameStateEndTick = Server()->Tick() - m_GameStartTick - TIMER_END / 2 * Server()->TickSpeed() + m_GameStateTimer;
		break;
	case IGS_GAME_RUNNING:
		// not effected
		break;
	}
}

int CGameControllerInstaCore::SnapFlagCarrierRed(int SnappingClient)
{
	int FlagCarrierRed = FLAG_MISSING;
	if(m_apFlags[TEAM_RED])
	{
		if(m_apFlags[TEAM_RED]->m_AtStand)
			FlagCarrierRed = FLAG_ATSTAND;
		else if(m_apFlags[TEAM_RED]->GetCarrier() && m_apFlags[TEAM_RED]->GetCarrier()->GetPlayer())
			FlagCarrierRed = m_apFlags[TEAM_RED]->GetCarrier()->GetPlayer()->GetCid();
		else
			FlagCarrierRed = FLAG_TAKEN;
	}
	return FlagCarrierRed;
}

int CGameControllerInstaCore::SnapFlagCarrierBlue(int SnappingClient)
{
	int FlagCarrierBlue = FLAG_MISSING;
	if(m_apFlags[TEAM_BLUE])
	{
		if(m_apFlags[TEAM_BLUE]->m_AtStand)
			FlagCarrierBlue = FLAG_ATSTAND;
		else if(m_apFlags[TEAM_BLUE]->GetCarrier() && m_apFlags[TEAM_BLUE]->GetCarrier()->GetPlayer())
			FlagCarrierBlue = m_apFlags[TEAM_BLUE]->GetCarrier()->GetPlayer()->GetCid();
		else
			FlagCarrierBlue = FLAG_TAKEN;
	}
	return FlagCarrierBlue;
}

int CGameControllerInstaCore::SnapTeamscoreRed(int SnappingClient)
{
	return m_aTeamscore[TEAM_RED];
}

int CGameControllerInstaCore::SnapTeamscoreBlue(int SnappingClient)
{
	return m_aTeamscore[TEAM_BLUE];
}

int CGameControllerInstaCore::SnapPlayerFlags7(int SnappingClient, CPlayer *pPlayer, int PlayerFlags7)
{
	// TODO: better server side demo support. Do not just return empty flags in that case.
	if(SnappingClient < 0 || SnappingClient >= MAX_CLIENTS)
		return PlayerFlags7;

	if(!IsPlayerReadyMode() || pPlayer->m_IsReadyToPlay)
		PlayerFlags7 |= protocol7::PLAYERFLAG_READY;
	if(pPlayer->m_IsDead && (!pPlayer->GetCharacter() || !pPlayer->GetCharacter()->IsAlive()))
		PlayerFlags7 |= protocol7::PLAYERFLAG_DEAD;
	// hack to let 0.7 players vote as spectators
	if(g_Config.m_SvSpectatorVotes && g_Config.m_SvSpectatorVotesSixup && pPlayer->GetTeam() == TEAM_SPECTATORS)
		PlayerFlags7 |= protocol7::PLAYERFLAG_DEAD;
	if(g_Config.m_SvHideAdmins && Server()->GetAuthedState(SnappingClient) == AUTHED_NO)
		PlayerFlags7 &= ~(protocol7::PLAYERFLAG_ADMIN);
	return PlayerFlags7;
}

void CGameControllerInstaCore::SnapClientInfo(int SnappingClient, CPlayer *pPlayer, CNetObj_ClientInfo *pClientInfo)
{
	if(!IsGameRunning() &&
		IsGamePaused() &&
		GameState() != IGameController::IGS_END_ROUND &&
		pPlayer->GetTeam() != TEAM_SPECTATORS &&
		(!IsPlayerReadyMode() || pPlayer->m_IsReadyToPlay))
	{
		char aReady[512];
		char aName[64];
		static const int MaxNameLen = MAX_NAME_LENGTH - (str_length("\xE2\x9C\x93") + 2);
		str_truncate(aName, sizeof(aName), Server()->ClientName(pPlayer->GetCid()), MaxNameLen);
		str_format(aReady, sizeof(aReady), "\xE2\x9C\x93 %s", aName);
		// 0.7 puts the checkmark at the end
		// we put it in the beginning because ddnet scoreboard cuts off long names
		// such as WWWWWWWWWW... which would also hide the checkmark in the end
		StrToInts(pClientInfo->m_aName, std::size(pClientInfo->m_aName), aReady);
	}

	// TODO: can we save clock cycles here?
	//       maybe only set it if the skin info manager has custom values
	//       something like if(pPlayer->m_SkinInfoManager.HasValues())
	//       which is just a cheap bool lookup
	const CTeeInfo &Info = pPlayer->m_SkinInfoManager.TeeInfoRef();
	StrToInts(pClientInfo->m_aSkin, std::size(pClientInfo->m_aSkin), Info.m_aSkinName);
	pClientInfo->m_UseCustomColor = Info.m_UseCustomColor;
	pClientInfo->m_ColorBody = Info.m_ColorBody;
	pClientInfo->m_ColorFeet = Info.m_ColorFeet;
}

void CGameControllerInstaCore::SnapDDNetPlayer(int SnappingClient, CPlayer *pPlayer, CNetObj_DDNetPlayer *pDDNetPlayer)
{
	if(SnappingClient < 0 || SnappingClient >= MAX_CLIENTS)
		return;

	if(g_Config.m_SvHideAdmins && Server()->GetAuthedState(SnappingClient) == AUTHED_NO)
		pDDNetPlayer->m_AuthLevel = AUTHED_NO;
}

bool CGameControllerInstaCore::SendClientInfo7(const protocol7::CNetMsg_Sv_ClientInfo *pClientInfo, int RealClientId, int ClientId, int Flags)
{
	protocol7::CNetMsg_Sv_ClientInfo Info = *pClientInfo;
	CPlayer *pPlayer = GetPlayerOrNullptr(RealClientId);
	if(pPlayer)
		Info.m_Team = GetPlayerTeam(pPlayer, true);
	// ddnet silences the native 0.7 join and leave messages and sends a chat
	// message for both 0.6 and 0.7
	// in ddnet-insta we use the new native join/leave message which 0.7 clients
	// can localize
	Info.m_Silent = false;
	Server()->SendPackMsg(&Info, Flags, ClientId);
	return true;
}

bool CGameControllerInstaCore::SendClientDrop7(const protocol7::CNetMsg_Sv_ClientDrop *pMsg, std::optional<int> RealClientId, int ClientId, int Flags)
{
	protocol7::CNetMsg_Sv_ClientDrop Msg = *pMsg;

	// CPlayer *pPlayer = GetPlayerOrNullptr(RealClientId.value_or(-1));

	// ddnet silences the native 0.7 join and leave messages and sends a chat
	// message for both 0.6 and 0.7
	// in ddnet-insta we use the new native join/leave message which 0.7 clients
	// can localize
	Msg.m_Silent = false;

	Server()->SendPackMsg(&Msg, Flags, ClientId);
	return true;
}

bool CGameControllerInstaCore::OnClientPacket(int ClientId, bool Sys, int MsgId, CNetChunk *pPacket, CUnpacker *pUnpacker)
{
	// make a copy so we can consume fields
	// without breaking the state for the server
	// in case we pass the packet on
	CUnpacker Unpacker = *pUnpacker;

	if(Sys && MsgId == NETMSG_RCON_AUTH && Server()->IsSixup(ClientId))
	{
		const char *pCredentials = Unpacker.GetString(CUnpacker::SANITIZE_CC);
		if(Unpacker.Error())
			return false;

		// check if 0.7 player sends valid credentials for
		// a ddnet rcon account in the format username:pass
		// in that case login and drop the message
		if(Server()->SixupUsernameAuth(ClientId, pCredentials))
			return true;
	}
	else if(Sys && MsgId == NETMSG_INFO)
	{
		const char *pVersion = Unpacker.GetString(CUnpacker::SANITIZE_CC);
		if(Unpacker.Error())
			return false;
		const char *pPassword = Unpacker.GetString(CUnpacker::SANITIZE_CC);
		if(Unpacker.Error())
			pPassword = nullptr;

		if(pPassword)
		{
			const auto &vPasswords = GameServer()->m_vPasswords;
			if(std::find(vPasswords.begin(), vPasswords.end(), pPassword) != vPasswords.end())
			{
				pPassword = g_Config.m_Password;
			}
		}

		CServer *pServer = static_cast<CServer *>(Server());
		pServer->OnNetMsgInfo(ClientId, pVersion, pPassword);
		return false;
	}

	return false;
}

bool CGameControllerInstaCore::UnfreezeOnHammerHit() const
{
	if(IsFngGameType())
		return false;
	return g_Config.m_SvFreezeHammer == 0;
}

void CGameControllerInstaCore::OnFireHook(CCharacter *pCharacter)
{
	pCharacter->GetPlayer()->m_RoundStats.m_Hooks++;
}

void CGameControllerInstaCore::OnMissedHook(CCharacter *pCharacter)
{
	pCharacter->GetPlayer()->m_RoundStats.m_HooksMissed++;
}

void CGameControllerInstaCore::OnHookAttachPlayer(CPlayer *pHookingPlayer, CPlayer *pHookedPlayer)
{
	pHookingPlayer->m_RoundStats.m_HooksHitPlayer++;
	if(g_Config.m_SvKillHook)
	{
		CCharacter *pChr = pHookedPlayer->GetCharacter();
		if(pChr)
			pChr->TakeDamage(vec2(0, 0), 10, pHookingPlayer->GetCid(), WEAPON_GAME);
	}
}

void CGameControllerInstaCore::OnFreeze(CPlayer *pPlayer)
{
}

void CGameControllerInstaCore::OnUnfreeze(CPlayer *pPlayer)
{
}

void CGameControllerInstaCore::StartRound()
{
	CGameControllerDDNet::StartRound();

	OnRoundStart(); // ddnet-insta
}

void CGameControllerInstaCore::EndRound()
{
	SetGameState(IGS_END_ROUND, TIMER_END);
}

void CGameControllerInstaCore::OnRoundEnd()
{
	dbg_msg("ddnet-insta", "match end");

	if(m_WasMysteryRound)
	{
		GameServer()->Console()->ExecuteFile(g_Config.m_SvMysteryRoundsResetFileName, IConsole::CLIENT_ID_UNSPECIFIED);
		m_WasMysteryRound = false;
	}

	std::vector<std::string> vTemp;
	while(Config()->m_SvMysteryRoundsChance && rand() % 101 <= Config()->m_SvMysteryRoundsChance)
	{
		if(vTemp.size() == m_vMysteryRounds.size())
			break;

		if(!m_WasMysteryRound)
		{
			GameServer()->Console()->ExecuteFile(Config()->m_SvMysteryRoundsResetFileName, IConsole::CLIENT_ID_UNSPECIFIED);
			GameServer()->SendChat(-1, TEAM_ALL, "MYSTERY ROUND!");
		}

		const char *pLine = GetMysteryRoundLine();
		if(!pLine)
			break;

		if(std::ranges::find(vTemp, pLine) != vTemp.end())
			continue;

		GameServer()->Console()->ExecuteLine(pLine, IConsole::CLIENT_ID_UNSPECIFIED);
		m_WasMysteryRound = true;
		vTemp.emplace_back(pLine);
	}
}

bool CGameControllerInstaCore::OnRaceFinish(CPlayer *pPlayer, int TimeTicks, const char *pTimestamp)
{
	if(g_Config.m_SvRaceStatsHttpEndpoints[0] != '\0')
	{
		char aStats[4048];
		GetPlayerStatsStr(pPlayer, aStats, sizeof(aStats));

		const int PayloadSize = str_length(aStats);
		const char *pUrls = g_Config.m_SvRaceStatsHttpEndpoints;
		char aUrl[1024];

		while((pUrls = str_next_token(pUrls, ",", aUrl, sizeof(aUrl))))
		{
			std::shared_ptr<IHttpRequest> pHttp = HttpPost(aUrl, (const unsigned char *)aStats, PayloadSize);
			pHttp->LogProgress(HTTPLOG::FAILURE);
			pHttp->IpResolve(IPRESOLVE::V4);
			pHttp->Timeout(CTimeout{4000, 15000, 500, 5});
			pHttp->HeaderString("Content-Type", "application/json");
			GameServer()->m_pHttp->Run(pHttp);
		}

		log_info("ddnet-insta", "published player stats on finish:\n%s", aStats);
	}
	return false;
}

bool CGameControllerInstaCore::OnRaceStart(int ClientId)
{
	if(g_Config.m_SvClearStatsOnRaceStart)
	{
		CPlayer *pPlayer = GetPlayerOrNullptr(ClientId);
		if(pPlayer)
			pPlayer->ResetStats();
	}
	return IGameController::OnRaceStart(ClientId);
}

bool CGameControllerInstaCore::IsPlaying(const CPlayer *pPlayer)
{
	// in zCatch and bomb in game players and spectators that are waiting to join
	// are considered active players
	//
	// only spectators that are alive are considered pure spectators
	//
	// all other modes never set m_IsDead to true
	return CGameControllerDDNet::IsPlaying(pPlayer) || pPlayer->m_IsDead;
}

bool CGameControllerInstaCore::OnChangeInfoNetMessage(const CNetMsg_Cl_ChangeInfo *pMsg, int ClientId)
{
	CPlayer *pPlayer = GameServer()->m_apPlayers[ClientId];
	if(!pPlayer)
		return false;

	// ratelimit info changes
	// if we are still looking up a name
	if(pPlayer->m_CheckClaimNameQueryResult != nullptr)
	{
		log_warn("names", "name change claim lookup ratelimit");
		return true;
	}

	if(g_Config.m_SvClaimableNames)
	{
		CNetMsg_Cl_ChangeInfo *pEditMsg = const_cast<CNetMsg_Cl_ChangeInfo *>(pMsg);

		// ddnet-insta added claimable names
		// if a user uses a claimed name without being logged in
		// to the correct account the server forces a rename
		// as soon as the user edits skin/clan/name in the menu
		// the client will attempt resending the name change until it matches
		// in that case we do want to whitelist this request
		// to avoid players getting muted without actually spamming the chat
		if(str_comp(pMsg->m_pName, pPlayer->m_DisplayName.WantedName()) == 0)
		{
			// the client requested to the name we already knows he wants
			// so lets skip the spam protection
			//
			// to avoid editing the ddnet code and cause git conflicts
			// we use a hack and edit the user sent request
			// so it no longer contains a rename
			pEditMsg->m_pName = Server()->ClientName(ClientId);
		}
	}

	return false;
}

void CGameControllerInstaCore::OnPlayerTick(class CPlayer *pPlayer)
{
	pPlayer->InstagibTick();

	if(Server()->Tick() % Server()->TickSpeed() == 0)
	{
		pPlayer->m_DeathsPerSeconds = 0;
	}

	// Server forced delayed team change
	if(pPlayer->m_ForceTeam.m_Tick > 0 && Server()->Tick() > pPlayer->m_ForceTeam.m_Tick)
	{
		int WantedTeam = pPlayer->m_ForceTeam.m_Team;
		if(pPlayer->GetTeam() != WantedTeam)
		{
			DoTeamChange(pPlayer, WantedTeam, false);
		}
		if(WantedTeam == TEAM_SPECTATORS)
			pPlayer->SetSpectatorId(pPlayer->m_ForceTeam.m_SpectatorId);
		pPlayer->m_ForceTeam.m_Tick = 0;
	}

	// Pending user request to join team waiting for condition
	if(pPlayer->m_RequestedTeam.has_value())
	{
		int WantedTeam = pPlayer->m_RequestedTeam.value().m_Team;
		if(CanUserJoinTeam(pPlayer, WantedTeam, nullptr, 0) == EAllowed::YES)
		{
			DoTeamChange(pPlayer, WantedTeam, true);
			pPlayer->m_RequestedTeam = std::nullopt;
		}
	}

	if(IsGamePaused())
	{
		// this is needed for the smart tournament chat
		// otherwise players get marked as afk during pause
		// and then the game is considered not competitive anymore
		// which is wrong
		pPlayer->UpdatePlaytime();

		// all these are set in player.cpp
		// ++m_RespawnTick;
		// ++m_DieTick;
		// ++m_PreviousDieTick;
		// ++m_JoinTick;
		// ++m_LastActionTick;
		// ++m_TeamChangeTick;
		++pPlayer->m_ScoreStartTick;
	}

	if(pPlayer->m_GameStateBroadcast)
	{
		char aBuf[512];
		str_format(
			aBuf,
			sizeof(aBuf),
			"GameState: %s                                                                                                                               ",
			GameStateToStr(GameState()));
		GameServer()->SendBroadcast(aBuf, pPlayer->GetCid());
	}

	// last toucher for fng and block
	CCharacter *pChr = pPlayer->GetCharacter();
	if(pChr && pChr->IsAlive())
	{
		int HookedId = pChr->Core()->HookedPlayer();
		if(HookedId >= 0 && HookedId < MAX_CLIENTS)
		{
			CPlayer *pHooked = GameServer()->m_apPlayers[HookedId];
			if(pHooked)
			{
				pHooked->UpdateLastToucher(pChr->GetPlayer()->GetCid(), WEAPON_HOOK);
			}
		}
	}
}

void CGameControllerInstaCore::OnCharacterTick(CCharacter *pChr)
{
	if(pChr->GetPlayer()->m_PlayerFlags & PLAYERFLAG_CHATTING)
		pChr->GetPlayer()->m_TicksSpentChatting++;

	bool IsFrozen = pChr->m_FreezeTime != 0;
	if(pChr->m_WasFrozenLastTick != IsFrozen)
	{
		if(pChr->m_FreezeTime)
			OnFreeze(pChr->GetPlayer());
		else
			OnUnfreeze(pChr->GetPlayer());
	}
	pChr->m_WasFrozenLastTick = IsFrozen;

	if(pChr->m_LastHookState != pChr->m_Core.m_HookState)
	{
		// idle can change to HOOK_GRABBED and other states in one tick
		// hook flying can be skipped if a tee for example hooks the ground below it
		if(pChr->m_LastHookState == HOOK_IDLE)
		{
			OnFireHook(pChr);
			if(pChr->m_Core.m_HookState == HOOK_RETRACTED ||
				pChr->m_Core.m_HookState == HOOK_RETRACT_START ||
				pChr->m_Core.m_HookState == HOOK_RETRACT_END)
			{
				OnMissedHook(pChr);
			}
		}
		if(pChr->m_LastHookState == HOOK_FLYING)
		{
			if(pChr->m_Core.m_HookState == HOOK_IDLE ||
				pChr->m_Core.m_HookState == HOOK_RETRACTED ||
				pChr->m_Core.m_HookState == HOOK_RETRACT_START ||
				pChr->m_Core.m_HookState == HOOK_RETRACT_END)
			{
				OnMissedHook(pChr);
			}
		}
	}

	pChr->m_LastHookState = pChr->m_Core.m_HookState;
}

void CGameControllerInstaCore::YouWillJoinSpecMessage(CPlayer *pPlayer, char *pMsg, size_t MsgLen)
{
	str_copy(pMsg, "You will join the spectators automatically once it is possible", MsgLen);
}

void CGameControllerInstaCore::YouWillJoinGameMessage(CPlayer *pPlayer, char *pMsg, size_t MsgLen)
{
	str_copy(pMsg, "You will join the game automatically once it is possible", MsgLen);
}

bool CGameControllerInstaCore::CanStillJoinDeadSpecGame(const CPlayer *pPlayerOrNullptr, char *pMsg, size_t MsgLen)
{
	if(!IsDeadSpecGameType())
		return true;
	if(m_Warmup)
		return true;
	if(NumActivePlayers() < 2)
		return true;
	if(!IsGameRunning())
		return true;

	// WARNING: being able to join games late just because there is a break is probably
	//          not wanted

	// if(GameState() == IGS_GAME_PAUSED)
	// 	return false;

	int NumDead = NumDeadSpecPlayers();
	int RoundAgeSeconds = (Server()->Tick() - m_RoundStartTick) / Server()->TickSpeed();

	// some sensible default for any kind of dead spec mode to avoid late joining
	// https://github.com/ddnet-insta/ddnet-insta/issues/566
	if(RoundAgeSeconds > 10 && NumDead > 3)
	{
		if(pMsg)
		{
			str_format(pMsg, MsgLen, "%d players already died, please wait for next round", NumDead);
			return false;
		}
	}
	return true;
}

int CGameControllerInstaCore::FreeInGameSlots()
{
	if(IsDeadSpecGameType())
	{
		int Players = 0;
		for(CPlayer *pPlayer : GameServer()->m_apPlayers)
		{
			if(!pPlayer)
				continue;
			// alive spectators are considered permanent spectators
			// they do not count as in game players
			// and do not occupy in game slots
			if(!pPlayer->m_IsDead && pPlayer->GetTeam() == TEAM_SPECTATORS)
				continue;

			Players++;
		}

		int Slots = Server()->MaxClients() - g_Config.m_SvSpectatorSlots;
		return std::max(0, Slots - Players);
	}

	return IGameController::FreeInGameSlots();
}

void CGameControllerInstaCore::SendSkinChangeToAllSixup(protocol7::CNetMsg_Sv_SkinChange *pMsg, CPlayer *pPlayer, bool ApplyNetworkClipping)
{
	if(!pPlayer->GetCharacter())
		return;

	if(!ApplyNetworkClipping)
	{
		Server()->SendPackMsg(pMsg, MSGFLAG_VITAL | MSGFLAG_NORECORD, -1);
		return;
	}

	for(CPlayer *pReceivingPlayer : GameServer()->m_apPlayers)
	{
		if(!pReceivingPlayer)
			continue;
		if(!Server()->IsSixup(pReceivingPlayer->GetCid()))
			continue;

		// TODO: this is a flawed attempt at determining who shows up in the bottom right hud
		//       https://github.com/ddnet-insta/ddnet-insta/issues/633
		const bool IsTopscorer = !GameServer()->m_pController->IsTeamPlay() && GameServer()->m_pController->HasWinningScore(pPlayer);

		// never clip when in scoreboard or the top scorer
		// to see the rainbow in scoreboard and hud in the bottom right
		if(!(pReceivingPlayer->m_PlayerFlags & PLAYERFLAG_SCOREBOARD) && !IsTopscorer)
			if(NetworkClipped(GameServer(), pReceivingPlayer->GetCid(), pPlayer->GetCharacter()->GetPos()))
				continue;

		Server()->SendPackMsg(pMsg, MSGFLAG_VITAL | MSGFLAG_NORECORD, pReceivingPlayer->GetCid());
	}
}

void CGameControllerInstaCore::UpdateSpawnWeapons(bool Silent, bool Apply)
{
	// these gametypes are weapon bound
	// so the always overwrite sv_spawn_weapons
	if(m_pGameType[0] == 'g' // gDM, gCTF
		|| m_pGameType[0] == 'i' // iDM, iCTF
		|| m_pGameType[0] == 'C' // CTF*
		|| m_pGameType[0] == 'T' // TDM*
		|| m_pGameType[0] == 'D') // DM*
	{
		if(!Silent)
		{
			Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "ddnet-insta", "WARNING: sv_spawn_weapons only has an effect in zCatch");
		}
	}
	if(str_find_nocase(m_pGameType, "fng"))
	{
		if(!Silent)
			Console()->Print(IConsole::OUTPUT_LEVEL_STANDARD, "ddnet-insta", "WARNING: use sv_gametype fng/solofng/bolofng/boomfng to change weapons in fng");
		return;
	}

	if(Apply)
	{
		const char *pWeapons = Config()->m_SvSpawnWeapons;
		if(!str_comp_nocase(pWeapons, "grenade"))
			m_SpawnWeapons = SPAWN_WEAPON_GRENADE;
		else if(!str_comp_nocase(pWeapons, "laser") || !str_comp_nocase(pWeapons, "rifle"))
			m_SpawnWeapons = SPAWN_WEAPON_LASER;
		else
		{
			dbg_msg("ddnet-insta", "WARNING: invalid spawn weapon falling back to grenade");
			m_SpawnWeapons = SPAWN_WEAPON_GRENADE;
		}

		m_DefaultWeapon = GetDefaultWeaponBasedOnSpawnWeapons();
	}
	else if(!Silent)
	{
		log_warn("ddnet-insta", "WARNING: reload required for spawn weapons to apply");
	}
}

int CGameControllerInstaCore::GetDefaultWeaponBasedOnSpawnWeapons() const
{
	switch(m_SpawnWeapons)
	{
	case SPAWN_WEAPON_LASER:
		return WEAPON_LASER;
	case SPAWN_WEAPON_GRENADE:
		return WEAPON_GRENADE;
	default:
		dbg_assert_failed("Invalid m_SpawnWeapons: %d", m_SpawnWeapons);
	}
	return WEAPON_GUN;
}

void CGameControllerInstaCore::SetSpawnWeapons(class CCharacter *pChr)
{
	int SpawnWeapons = CGameControllerInstaCore::GetSpawnWeapons(pChr->GetPlayer()->GetCid());
	switch(SpawnWeapons)
	{
	case SPAWN_WEAPON_LASER:
		pChr->GiveWeapon(WEAPON_LASER, false);
		break;
	case SPAWN_WEAPON_GRENADE:
		pChr->GiveWeapon(WEAPON_GRENADE, false, g_Config.m_SvGrenadeAmmoRegen ? g_Config.m_SvGrenadeAmmoRegenNum : -1);
		break;
	default:
		dbg_assert_failed("Invalid SpawnWeapons: %d", SpawnWeapons);
	}
}

void CGameControllerInstaCore::OnUpdateSpectatorVotesConfig()
{
	// spec votes was activated
	// spoof all specatators to in game dead specs for 0.7
	// so the client side knows it can call votes
	if(g_Config.m_SvSpectatorVotes && g_Config.m_SvSpectatorVotesSixup)
	{
		for(CPlayer *pPlayer : GameServer()->m_apPlayers)
		{
			if(!pPlayer)
				continue;
			if(pPlayer->GetTeam() != TEAM_SPECTATORS)
				continue;
			if(!Server()->IsSixup(pPlayer->GetCid()))
				continue;

			// Every sixup client only needs to see it self as spectator
			// It does not care about others
			protocol7::CNetMsg_Sv_Team Msg;
			Msg.m_ClientId = pPlayer->GetCid();
			Msg.m_Team = TEAM_RED; // fake
			Msg.m_Silent = true;
			Msg.m_CooldownTick = 0;
			Server()->SendPackMsg(&Msg, MSGFLAG_VITAL | MSGFLAG_NORECORD, pPlayer->GetCid());

			pPlayer->m_IsFakeDeadSpec = true;
		}
	}
	else
	{
		// spec votes were deactivated
		// so revert spoofed in game teams back to regular spectators
		// make sure this does not mess with ACTUAL dead spec tees
		for(CPlayer *pPlayer : GameServer()->m_apPlayers)
		{
			if(!pPlayer)
				continue;
			if(!Server()->IsSixup(pPlayer->GetCid()))
				continue;
			if(!pPlayer->m_IsFakeDeadSpec)
				continue;

			if(pPlayer->GetTeam() != TEAM_SPECTATORS)
			{
				log_error("ddnet-insta", "ERROR: tried to move player back to team=%d but expected spectators", pPlayer->GetTeam());
			}

			protocol7::CNetMsg_Sv_Team Msg;
			Msg.m_ClientId = pPlayer->GetCid();
			Msg.m_Team = pPlayer->GetTeam(); // restore real team
			Msg.m_Silent = true;
			Msg.m_CooldownTick = 0;
			Server()->SendPackMsg(&Msg, MSGFLAG_VITAL | MSGFLAG_NORECORD, pPlayer->GetCid());

			pPlayer->m_IsFakeDeadSpec = false;
		}
	}
}

void CGameControllerInstaCore::RestoreFreezeStateOnRejoin(CPlayer *pPlayer)
{
	const NETADDR *pAddr = Server()->ClientAddr(pPlayer->GetCid());

	bool Match = false;
	int Index = -1;
	for(const auto &Quitter : m_vFrozenQuitters)
	{
		Index++;
		if(!net_addr_comp_noport(&Quitter, pAddr))
		{
			Match = true;
			break;
		}
	}

	if(Match)
	{
		log_info("ddnet-insta", "a frozen player rejoined removing slot %d (%" PRIzu " left)", Index, m_vFrozenQuitters.size() - 1);
		m_vFrozenQuitters.erase(m_vFrozenQuitters.begin() + Index);
		pPlayer->FreezeOnSpawn(
			20,
			"'%s' spawned frozen because he quit while being frozen",
			Server()->ClientName(pPlayer->GetCid()));
	}
}

bool CGameControllerInstaCore::IsStatTrack(char *pReason, int SizeOfReason)
{
	if(pReason)
		pReason[0] = '\0';

	if(g_Config.m_SvAlwaysTrackStats)
	{
		if(g_Config.m_SvDebugStats)
			log_debug("stats", "tracking stats no matter what because sv_always_track_stats is set");
		return true;
	}

	if(IsWarmup())
	{
		if(pReason)
			str_copy(pReason, "warmup", SizeOfReason);
		return false;
	}

	int MinPlayers = IsTeamPlay() ? 3 : 2;
	int Count = NumConnectedIps();
	bool Track = Count >= MinPlayers;
	if(g_Config.m_SvDebugStats)
		log_debug("stats", "connected unique ips=%d (%d+ needed to track) tracking=%d", Count, MinPlayers, Track);

	if(!Track)
	{
		if(pReason)
			str_copy(pReason, "not enough players", SizeOfReason);
	}

	return Track;
}

void CGameControllerInstaCore::SaveStatsOnRoundEnd(CPlayer *pPlayer)
{
	char aMsg[512] = {0};
	bool Won = IsWinner(pPlayer, aMsg, sizeof(aMsg));
	bool Lost = IsLoser(pPlayer);
	// dbg_msg("stats", "winner=%d loser=%d msg=%s name: %s", Won, Lost, aMsg, Server()->ClientName(pPlayer->GetCid()));
	if(aMsg[0])
		GameServer()->SendChatTarget(pPlayer->GetCid(), aMsg);

	dbg_msg("stats", "saving round stats of player '%s' win=%d loss=%d msg='%s'", Server()->ClientName(pPlayer->GetCid()), Won, Lost, aMsg);

	// the spree can not be incremented if stat track is off
	// but the best spree will be counted even if it is off
	// this ensures that the spree of a player counts that
	// dominated the entire server into rq and never died
	if(pPlayer->Spree() > pPlayer->m_Stats.m_BestSpree)
	{
		log_info("stats", "player '%s' has a spree of %d kills that was not tracked (force tracking it now)", Server()->ClientName(pPlayer->GetCid()), pPlayer->Spree());
		log_info("stats", "player '%s' currently has %d tracked kills", Server()->ClientName(pPlayer->GetCid()), pPlayer->m_Stats.m_Kills);
		pPlayer->m_Stats.m_BestSpree = pPlayer->Spree();
	}
	if(IsStatTrack())
	{
		if(Won)
		{
			pPlayer->m_Stats.m_Wins++;
			pPlayer->m_Stats.m_Points++;
			pPlayer->m_Stats.m_WinPoints += WinPointsForWin(pPlayer);
		}
		if(Lost)
			pPlayer->m_Stats.m_Losses++;
	}

	Db()->Stats()->SaveRoundStats(Server()->ClientName(pPlayer->GetCid()), StatsTable(), &pPlayer->m_Stats);

	// instead of doing a db write and read for ALL players
	// on round end we manually sum up the stats for save servers
	// this means that if someone else is using the same name on
	// another server the stats will be outdated
	// but that is fine
	//
	// saved stats are a gimmic not a source of truth
	pPlayer->m_SavedStats.Merge(&pPlayer->m_Stats);
	if(m_pExtraColumns)
		m_pExtraColumns->MergeStats(&pPlayer->m_SavedStats, &pPlayer->m_Stats);

	pPlayer->ResetStats();
}

void CGameControllerInstaCore::SaveStatsOnDisconnect(CPlayer *pPlayer)
{
	if(!pPlayer)
		return;
	if(!pPlayer->m_Stats.HasValues(m_pExtraColumns))
		return;

	// the spree can not be incremented if stat track is off
	// but the best spree will be counted even if it is off
	// this ensures that the spree of a player counts that
	// dominated the entire server into rq and never died
	if(pPlayer->Spree() > pPlayer->m_Stats.m_BestSpree)
		pPlayer->m_Stats.m_BestSpree = pPlayer->Spree();

	// rage quit during a round counts as loss
	bool CountAsLoss = true;
	const char *pLossReason = "rage quit";

	// unless there are not enough players to track stats
	// fast capping alone on a server should never increment losses
	if(!IsStatTrack())
	{
		CountAsLoss = false;
		pLossReason = "stat track is off";
	}

	// unless you are just a spectator
	if(pPlayer->GetTeam() == TEAM_SPECTATORS)
	{
		int SpectatorTicks = Server()->Tick() - pPlayer->m_LastSetTeam;
		int SpectatorSeconds = SpectatorTicks / Server()->TickSpeed();
		if(SpectatorSeconds > 60)
		{
			CountAsLoss = false;
			pLossReason = "player is spectator";
		}
		// dbg_msg("stats", "spectator since %d seconds", SpectatorSeconds);
	}

	// if the quitting player was about to win
	// it does not count as a loss either
	if(HasWinningScore(pPlayer))
	{
		CountAsLoss = false;
		pLossReason = "player has winning score";
	}

	// require at least one death to count aborting a game as loss
	if(!pPlayer->m_Stats.m_Deaths)
	{
		CountAsLoss = false;
		pLossReason = "player never died";
	}

	int RoundTicks = Server()->Tick() - m_GameStartTick;
	int ConnectedTicks = Server()->Tick() - pPlayer->m_JoinTick;
	int RoundSeconds = RoundTicks / Server()->TickSpeed();
	int ConnectedSeconds = ConnectedTicks / Server()->TickSpeed();

	// dbg_msg(
	// 	"disconnect",
	// 	"round_ticks=%d (%ds)   connected_ticks=%d (%ds)",
	// 	RoundTicks,
	// 	RoundSeconds,
	// 	ConnectedTicks,
	// 	ConnectedSeconds);

	// the player has to be playing in that round for at least one minute
	// for it to count as a loss
	//
	// this protects from reconnecting stat griefers
	// and also makes sure that casual short connects don't count as loss
	if(RoundSeconds < 60 || ConnectedSeconds < 60)
	{
		CountAsLoss = false;
		pLossReason = "player did not play long enough";
	}

	if(CountAsLoss)
		pPlayer->m_Stats.m_Losses++;

	dbg_msg("sql", "saving stats of disconnecting player '%s' CountAsLoss=%d (%s)", Server()->ClientName(pPlayer->GetCid()), CountAsLoss, pLossReason);
	Db()->Stats()->SaveRoundStats(Server()->ClientName(pPlayer->GetCid()), StatsTable(), &pPlayer->m_Stats);
}

void CGameControllerInstaCore::LoadNewPlayerNameData(CPlayer *pPlayer)
{
	pPlayer->m_SavedStats.Reset();
	Db()->Stats()->LoadInstaPlayerData(pPlayer->GetCid(), m_pStatsTable);
}

void CGameControllerInstaCore::OnLoadedNameStats(const CSqlStatsPlayer *pStatsOrNullptr, const char *pName, class CPlayer *pPlayer)
{
	if(!pPlayer)
		return;
	if(!pStatsOrNullptr)
	{
		if(g_Config.m_SvDebugStats)
		{
			log_info(
				"stats",
				"lookup for cid=%d finished, the name='%s' did not collect any stats yet",
				pPlayer->GetCid(),
				pName);
			if(str_comp(Server()->ClientName(pPlayer->GetCid()), pName))
			{
				// we do not really expect this to be hit because the rename
				// should have cleared out the old pending worker job
				log_warn(
					"stats",
					" warning the current player name '%s' differs from the looked up name",
					Server()->ClientName(pPlayer->GetCid()));
			}
		}
		return;
	}

	pPlayer->m_SavedStats = *pStatsOrNullptr;

	if(g_Config.m_SvDebugStats > 1)
	{
		dbg_msg("ddnet-insta", "copied stats:");
		pPlayer->m_SavedStats.Dump(m_pExtraColumns);
	}
}

void CGameControllerInstaCore::Anticamper()
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		CCharacter *pChr = pPlayer->GetCharacter();

		//Dont do anticamper if there is no character
		if(!pChr)
		{
			pPlayer->m_CampTick = -1;
			pPlayer->m_SentCampMsg = false;
			continue;
		}

		//Dont do anticamper if player is already frozen
		if(pChr->m_FreezeTime > 0 || pChr->GetCore().m_DeepFrozen)
		{
			pPlayer->m_CampTick = -1;
			pPlayer->m_SentCampMsg = false;
			continue;
		}

		int AnticamperTime = g_Config.m_SvAnticamperTime;
		int AnticamperRange = g_Config.m_SvAnticamperRange;

		if(pPlayer->m_CampTick == -1)
		{
			pPlayer->m_CampPos = pChr->m_Pos;
			pPlayer->m_CampTick = Server()->Tick() + Server()->TickSpeed() * AnticamperTime;
		}

		// Check if the player is moving
		if((pPlayer->m_CampPos.x - pChr->m_Pos.x >= (float)AnticamperRange || pPlayer->m_CampPos.x - pChr->m_Pos.x <= -(float)AnticamperRange) || (pPlayer->m_CampPos.y - pChr->m_Pos.y >= (float)AnticamperRange || pPlayer->m_CampPos.y - pChr->m_Pos.y <= -(float)AnticamperRange))
		{
			pPlayer->m_CampTick = -1;
			pPlayer->m_SentCampMsg = false;
		}

		// Send warning to the player
		if(pPlayer->m_CampTick <= Server()->Tick() + Server()->TickSpeed() * 5 && pPlayer->m_CampTick != -1 && !pPlayer->m_SentCampMsg)
		{
			GameServer()->SendBroadcast("ANTICAMPER: Move or die", pPlayer->GetCid());
			pPlayer->m_SentCampMsg = true;
		}

		// Kill him
		if((pPlayer->m_CampTick <= Server()->Tick()) && (pPlayer->m_CampTick > 0))
		{
			if(g_Config.m_SvAnticamperFreeze)
			{
				//Freeze player
				pChr->Freeze(g_Config.m_SvAnticamperFreeze);
				GameServer()->CreateSound(pChr->m_Pos, SOUND_PLAYER_PAIN_LONG);

				//Reset anticamper
				pPlayer->m_CampTick = -1;
				pPlayer->m_SentCampMsg = false;

				continue;
			}
			else
			{
				//Kill Player
				pChr->Die(pPlayer->GetCid(), WEAPON_WORLD);

				//Reset counter on death
				pPlayer->m_CampTick = -1;
				pPlayer->m_SentCampMsg = false;

				continue;
			}
		}
	}
}

void CGameControllerInstaCore::ApplyVanillaDamage(int &Dmg, int From, int Weapon, CCharacter *pCharacter)
{
	CPlayer *pPlayer = pCharacter->GetPlayer();
	if(From == pPlayer->GetCid())
	{
		// m_pPlayer only inflicts half damage on self
		Dmg = std::max(1, Dmg / 2);
	}

	pCharacter->m_DamageTaken++;

	// create healthmod indicator
	if(Server()->Tick() < pCharacter->m_DamageTakenTick + 25)
	{
		// make sure that the damage indicators doesn't group together
		GameServer()->CreateDamageInd(pCharacter->m_Pos, pCharacter->m_DamageTaken * 0.25f, Dmg);
	}
	else
	{
		pCharacter->m_DamageTaken = 0;
		GameServer()->CreateDamageInd(pCharacter->m_Pos, 0, Dmg);
	}

	if(Dmg)
	{
		if(pCharacter->m_Armor)
		{
			if(Dmg > 1)
			{
				pCharacter->m_Health--;
				Dmg--;
			}

			if(Dmg > pCharacter->m_Armor)
			{
				Dmg -= pCharacter->m_Armor;
				pCharacter->m_Armor = 0;
			}
			else
			{
				pCharacter->m_Armor -= Dmg;
				Dmg = 0;
			}
		}
	}

	pCharacter->m_DamageTakenTick = Server()->Tick();

	if(Dmg > 2)
		GameServer()->CreateSound(pCharacter->m_Pos, SOUND_PLAYER_PAIN_LONG);
	else
		GameServer()->CreateSound(pCharacter->m_Pos, SOUND_PLAYER_PAIN_SHORT);
}

void CGameControllerInstaCore::MakeTextPoints(vec2 Pos, int Points, int Seconds, CClientMask Mask, ETextType TextType) const
{
	if(!g_Config.m_SvTextPoints)
		return;

	char aText[16];
	if(Points >= 0)
		str_format(aText, sizeof(aText), "+%d", Points);
	else
		str_format(aText, sizeof(aText), "%d", Points);
	Pos.y -= 60.0f;

	switch(TextType)
	{
	case ETextType::NONE:
	case ETextType::LASER:
		new CLaserText(&GameServer()->m_World, Mask, Pos, Server()->TickSpeed() * Seconds, aText);
		break;
	case ETextType::PROJECTILE:
		new CProjectileText(&GameServer()->m_World, Mask, Pos, Server()->TickSpeed() * Seconds, aText);
		break;
	}
} // NOLINT(clang-analyzer-unix.Malloc)

void CGameControllerInstaCore::DoDamageHitSound(int KillerId)
{
	if(KillerId < 0 || KillerId >= MAX_CLIENTS)
		return;
	CPlayer *pKiller = GameServer()->m_apPlayers[KillerId];
	if(!pKiller)
		return;

	// do damage Hit sound
	CClientMask Mask = CClientMask().set(KillerId);
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(!GameServer()->m_apPlayers[i])
			continue;

		if(GameServer()->m_apPlayers[i]->GetTeam() == TEAM_SPECTATORS && GameServer()->m_apPlayers[i]->SpectatorId() == KillerId)
			Mask.set(i);
	}
	GameServer()->CreateSound(pKiller->m_ViewPos, SOUND_HIT, Mask);
}

void CGameControllerInstaCore::DoSpikeKillSound(int VictimId, int KillerId)
{
	if(VictimId < 0 || VictimId >= MAX_CLIENTS || KillerId < 0 || KillerId >= MAX_CLIENTS)
		return;
	auto *pVictim = GameServer()->m_apPlayers[VictimId];
	if(!pVictim)
		return;
	if(g_Config.m_SvSpikeSound == 1)
	{
		CClientMask Mask = CClientMask().set(KillerId);
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			if(!GameServer()->m_apPlayers[i])
				continue;

			if(GameServer()->m_apPlayers[i]->GetTeam() == TEAM_SPECTATORS && GameServer()->m_apPlayers[i]->SpectatorId() == KillerId)
				Mask.set(i);
		}
		const auto *pKiller = GameServer()->m_apPlayers[KillerId];
		GameServer()->CreateSound(pKiller ? pKiller->m_ViewPos : pVictim->m_ViewPos, SOUND_CTF_CAPTURE, Mask);
	}
	else if(g_Config.m_SvSpikeSound == 2)
	{
		auto *pVictimChr = pVictim->GetCharacter();
		if(pVictimChr)
		{
			CClientMask Mask = pVictimChr->TeamMask();
			Mask.reset(KillerId);
			GameServer()->CreateSound(pVictimChr->GetPos(), SOUND_CTF_GRAB_PL, Mask);
			GameServer()->CreateSoundGlobal(SOUND_CTF_CAPTURE, KillerId);
		}
	}
}

int CGameControllerInstaCore::NumConnectedIps()
{
	if(!m_InvalidateConnectedIpsCache)
		return m_NumConnectedIpsCached;

	m_InvalidateConnectedIpsCache = false;
	m_NumConnectedIpsCached = Server()->DistinctClientCount();
	return m_NumConnectedIpsCached;
}

int CGameControllerInstaCore::NumActivePlayers()
{
	int Active = 0;
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer && (pPlayer->GetTeam() != TEAM_SPECTATORS || pPlayer->m_IsDead))
			Active++;
	return Active;
}

int CGameControllerInstaCore::NumAlivePlayers()
{
	int Alive = 0;
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer && pPlayer->GetCharacter())
			Alive++;
	return Alive;
}

int CGameControllerInstaCore::NumDeadSpecPlayers()
{
	int Dead = 0;
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer && pPlayer->m_IsDead && pPlayer->GetTeam() == TEAM_SPECTATORS)
			Dead++;
	return Dead;
}

int CGameControllerInstaCore::NumNonDeadActivePlayers()
{
	int Alive = 0;
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer && !pPlayer->m_IsDead && pPlayer->GetTeam() != TEAM_SPECTATORS)
			Alive++;
	return Alive;
}

int CGameControllerInstaCore::GetHighestSpreeClientId()
{
	int ClientId = -1;
	int Spree = 0;
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;
		if(pPlayer->Spree() <= Spree)
			continue;

		ClientId = pPlayer->GetCid();
		Spree = pPlayer->Spree();
	}
	return ClientId;
}

int CGameControllerInstaCore::GetFirstAlivePlayerId()
{
	for(const CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer && pPlayer->GetCharacter())
			return pPlayer->GetCid();
	return -1;
}

void CGameControllerInstaCore::KillAllPlayers()
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
	{
		if(!pPlayer)
			continue;

		pPlayer->KillCharacter();
	}
}

void CGameControllerInstaCore::AddSpree(class CPlayer *pPlayer)
{
	if(!IsStatTrack())
	{
		pPlayer->m_UntrackedSpree++;
		return;
	}

	pPlayer->m_Spree++;
	const int NumMsg = 5;
	char aBuf[128];

	if(g_Config.m_SvKillingspreeKills > 0 && pPlayer->Spree() % g_Config.m_SvKillingspreeKills == 0)
	{
		static const char aaSpreeMsg[NumMsg][32] = {"is on a killing spree", "is on a rampage", "is dominating", "is unstoppable", "is godlike"};
		int No = pPlayer->Spree() / g_Config.m_SvKillingspreeKills;

		str_format(aBuf, sizeof(aBuf), "'%s' %s with %d kills!", Server()->ClientName(pPlayer->GetCid()), aaSpreeMsg[(No > NumMsg - 1) ? NumMsg - 1 : No], pPlayer->Spree());
		GameServer()->SendChat(-1, TEAM_ALL, aBuf);
	}
}

void CGameControllerInstaCore::EndSpree(class CPlayer *pPlayer, class CPlayer *pKiller)
{
	if(g_Config.m_SvKillingspreeKills > 0 && pPlayer->Spree() >= g_Config.m_SvKillingspreeKills)
	{
		CCharacter *pChr = pPlayer->GetCharacter();

		if(pChr)
		{
			GameServer()->CreateSound(pChr->m_Pos, SOUND_GRENADE_EXPLODE);
			// GameServer()->CreateExplosion(pChr->m_Pos,  pPlayer->GetCid(), WEAPON_GRENADE, true, -1, -1);
			CNetEvent_Explosion *pEvent = GameServer()->m_Events.Create<CNetEvent_Explosion>(CClientMask());
			if(pEvent)
			{
				pEvent->m_X = (int)pChr->m_Pos.x;
				pEvent->m_Y = (int)pChr->m_Pos.y;
			}

			char aBuf[128];
			str_format(aBuf, sizeof(aBuf), "'%s' %d-kills killing spree was ended by '%s'",
				Server()->ClientName(pPlayer->GetCid()), pPlayer->Spree(), Server()->ClientName(pKiller->GetCid()));
			GameServer()->SendChat(-1, TEAM_ALL, aBuf);
		}
	}
	// pPlayer->m_GotAward = false;

	if(pPlayer->m_Stats.m_BestSpree < pPlayer->Spree())
		pPlayer->m_Stats.m_BestSpree = pPlayer->Spree();
	pPlayer->m_Spree = 0;
	pPlayer->m_UntrackedSpree = 0;
}

CPlayer *CGameControllerInstaCore::GetPlayerByUniqueId(uint32_t UniqueId)
{
	for(CPlayer *pPlayer : GameServer()->m_apPlayers)
		if(pPlayer && pPlayer->GetUniqueCid() == UniqueId)
			return pPlayer;
	return nullptr;
}

const char *CGameControllerInstaCore::GetMysteryRoundLine()
{
	if(m_vMysteryRounds.empty())
		return nullptr;

	if(m_vMysteryRounds.size() == 1)
		return m_vMysteryRounds[0].c_str();

	size_t SelectedIndex;
	do
	{
		SelectedIndex = GameServer()->m_Prng.RandomBits() % m_vMysteryRounds.size();
	} while(m_vMysteryRounds.size() > 1 && SelectedIndex == m_LastMysteryLine);

	m_LastMysteryLine = SelectedIndex;
	return m_vMysteryRounds[m_LastMysteryLine].c_str();
}
