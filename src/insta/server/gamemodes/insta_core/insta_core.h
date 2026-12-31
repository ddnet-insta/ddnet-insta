#ifndef INSTA_SERVER_GAMEMODES_INSTA_CORE_INSTA_CORE_H
#define INSTA_SERVER_GAMEMODES_INSTA_CORE_INSTA_CORE_H

#include <generated/insta/mode_account.h>
#include <generated/protocol7.h>

#include <game/server/gamemodes/ddnet.h>
#include <game/server/player.h>

#include <insta/server/dead_spec_controller.h>
#include <insta/server/enums.h>
#include <insta/server/ratelimits.h>

// base functionality of the ddnet-insta server
// should be inherited from in all gametypes
// it aims to be more generic than the base pvp controller
// and makes no assumption about your gameplay
// so it can also be used for ddrace based gamemodes
//
// the general rule of what should go into base pvp and what into insta core
// is the following:
// As much as possible should go into insta core so everyone can use it.
// Unless it is something that could be possibly unwanted by any gametype
// even ones not included in ddnet-insta. So everything that can not be turned off
// or ignored and could bother someone should go into the base pvp controller.
// Everything else into the insta core controller.
class CGameControllerInstaCore : public CGameControllerDDNet
{
public:
	CGameControllerInstaCore(class CGameContext *pGameServer);
	~CGameControllerInstaCore() override;

	// convenience accessors to copy code from gamecontext to the instagib controller
	class IServer *Server() const { return GameServer()->Server(); }
	class CConfig *Config() { return GameServer()->Config(); }
	class IConsole *Console() { return GameServer()->Console(); }
	class IStorage *Storage() { return GameServer()->Storage(); }

	void SendChatTarget(int To, const char *pText, int Flags = CGameContext::FLAG_SIX | CGameContext::FLAG_SIXUP) const;
	void SendChat(int ClientId, int Team, const char *pText, int SpamProtectionClientId = -1, int Flags = CGameContext::FLAG_SIX | CGameContext::FLAG_SIXUP);
	void SendChatSpectators(const char *pMessage, int Flags);

	void OnInfoChatCmd(IConsole::IResult *pResult, void *pUserData) override;
	void OnCreditsChatCmd(IConsole::IResult *pResult, void *pUserData) override;
	bool OnTeamChatCmd(IConsole::IResult *pResult) override;
	void OnKillChatCmd(IConsole::IResult *pResult, void *pUserData) override;

	void OnReset() override;
	void OnInit(bool ServerStart) override;
	void OnPlayerConnect(CPlayer *pPlayer) override;
	void OnPlayerDisconnect(CPlayer *pPlayer, const char *pReason) override;

	// contains the base logic needed to make insta core work
	// such as ip storage tracking and frozen quitter tracking
	// you almost never want to not run this code
	virtual void InstaCoreDisconnect(CPlayer *pPlayer, const char *pReason);

	// logs the disconnect to console
	// and prints it to the chat
	// you can override this to silence the message or change it
	virtual void PrintDisconnect(CPlayer *pPlayer, const char *pReason);

	// prints the join message into public chat
	// you can override this to silence the message or change it
	virtual void PrintConnect(CPlayer *pPlayer, const char *pName);

	// prints the mod welcome and version message
	// called on join
	virtual void PrintModWelcome(CPlayer *pPlayer);

	// Call this in your tick method if you want ctf (capture the flag) flags
	virtual void FlagTick();

	virtual void OnPlayerTick(class CPlayer *pPlayer);
	virtual void OnCharacterTick(class CCharacter *pChr);

	bool DropFlag(class CCharacter *pChr) override;
	void OnFlagReturn(CFlag *pFlag, CPlayer *pPlayer) override;
	void OnFlagGrab(CFlag *pFlag) override;
	void OnFlagCapture(CFlag *pFlag, float Time, int TimeTicks) override;

	int CreateTee(const char *pName) override;
	void DropTee(int ClientId) override;
	void OnCharacterSpawn(class CCharacter *pChr) override;
	int OnCharacterDeath(class CCharacter *pVictim, class CPlayer *pKiller, int Weapon) override;
	void Tick() override;
	bool OnVoteNetMessage(const CNetMsg_Cl_Vote *pMsg, int ClientId) override;
	bool OnSetTeamNetMessage(const CNetMsg_Cl_SetTeam *pMsg, int ClientId) override;
	void DoTeamChange(CPlayer *pPlayer, int Team, bool DoChatMsg) override;
	bool OnKillNetMessage(int ClientId) override;
	bool CanSelfkillWhileFrozen(class CPlayer *pPlayer) override;
	bool CanSelfkill(class CPlayer *pPlayer, char *pErrorReason, int ErrorReasonSize) override;
	bool DoSomethingElseInsteadOfSelfkill(CPlayer *pPlayer) override;
	EAllowed CanUserJoinTeam(class CPlayer *pPlayer, int Team, char *pErrorReason, int ErrorReasonSize) override;
	int GetPlayerTeam(class CPlayer *pPlayer, bool Sixup) override;
	int GetAutoTeam(int NotThisId) override;
	bool CanJoinTeam(int Team, int NotThisId, char *pErrorReason, int ErrorReasonSize) override;
	bool IsValidTeam(int Team) override;
	const char *GetTeamName(int Team) override;
	bool CanSpawn(int Team, vec2 *pOutPos, int DDTeam) override;
	void SendDeathInfoMessage(CCharacter *pVictim, int Killer, int Weapon, int ModeSpecial) override;
	bool OnSkinChange7(protocol7::CNetMsg_Cl_SkinChange *pMsg, int ClientId) override;
	void OnClientDataPersist(CPlayer *pPlayer, CGameContext::CPersistentClientData *pData) override;
	void OnClientDataRestore(CPlayer *pPlayer, const CGameContext::CPersistentClientData *pData) override;
	void OnDataPersist(CGameContext::CPersistentData *pData) override;
	void OnDataRestore(const CGameContext::CPersistentData *pData) override;
	void RoundInitPlayer(class CPlayer *pPlayer) override;
	void InitPlayer(class CPlayer *pPlayer) override;
	void Snap(int SnappingClient) override;
	void SnapGameInfoEx(int SnappingClient, CNetObj_GameInfoEx *pGameInfoEx) override;
	void SnapGameData7(int SnappingClient, protocol7::CNetObj_GameData *pGameData) override;
	int SnapFlagCarrierRed(int SnappingClient) override;
	int SnapFlagCarrierBlue(int SnappingClient) override;
	int SnapTeamscoreRed(int SnappingClient) override;
	int SnapTeamscoreBlue(int SnappingClient) override;
	int SnapPlayerFlags7(int SnappingClient, CPlayer *pPlayer, int PlayerFlags7) override;
	void SnapClientInfo(int SnappingClient, CPlayer *pPlayer, CNetObj_ClientInfo *pClientInfo) override;
	void SnapDDNetPlayer(int SnappingClient, CPlayer *pPlayer, CNetObj_DDNetPlayer *pDDNetPlayer) override;
	bool SendClientInfo7(const protocol7::CNetMsg_Sv_ClientInfo *pClientInfo, int RealClientId, int ClientId, int Flags) override;
	bool SendClientDrop7(const protocol7::CNetMsg_Sv_ClientDrop *pMsg, std::optional<int> RealClientId, int ClientId, int Flags) override;
	bool OnClientPacket(int ClientId, bool Sys, int MsgId, struct CNetChunk *pPacket, class CUnpacker *pUnpacker) override;
	bool UnfreezeOnHammerHit() const override;
	void OnFireHook(class CCharacter *pCharacter) override;
	void OnMissedHook(class CCharacter *pCharacter) override;
	void OnHookAttachPlayer(class CPlayer *pHookingPlayer, class CPlayer *pHookedPlayer) override;
	void OnFreeze(CPlayer *pPlayer) override;
	void OnUnfreeze(CPlayer *pPlayer) override;
	void StartRound() override;
	void EndRound() override;
	void OnRoundEnd() override;
	bool OnRaceFinish(class CPlayer *pPlayer, int TimeTicks, const char *pTimestamp) override;
	bool OnRaceStart(int ClientId) override;
	bool IsPureDDNetGameType() const override { return false; }
	bool IsPlaying(const CPlayer *pPlayer) override;
	bool OnChangeInfoNetMessage(const CNetMsg_Cl_ChangeInfo *pMsg, int ClientId) override;

	CDeadSpecController *m_pDeadSpecController = nullptr;
	void YouWillJoinSpecMessage(CPlayer *pPlayer, char *pMsg, size_t MsgLen) override;
	void YouWillJoinGameMessage(CPlayer *pPlayer, char *pMsg, size_t MsgLen) override;
	bool CanStillJoinDeadSpecGame(const CPlayer *pPlayerOrNullptr, char *pMsg, size_t MsgLen) override;
	int FreeInGameSlots() override;

	/****************
	 * accounts.cpp *
	 ****************/

	// WARNING: only call this in your gamemodes constructor.
	void EnableAccTable(EExtraAccTable Table);
	void CreateAccountsTable() override;
	void OnLogin(const CAccount *pAccount, class CPlayer *pPlayer) override;
	void OnRegister(class CPlayer *pPlayer) override;
	void LogoutAccount(class CPlayer *pPlayer, const char *pSuccessMessage, bool IsDisconnect) override;
	void LogoutAllAccounts(const char *pSuccessMessage = "Logged out of account") override;
	void OnLogout(class CPlayer *pPlayer, const char *pMessage) override;
	void OnShutdown() override;
	void OnBeforeReload() override;
	// when we switch to the "ddnet" gametype that supports no accounts
	// we need to logout all users in the database to avoid it getting into bad state
	void CheckLogoutNeededBeforeGametypeSwitch();
	void RequestChangePassword(class CPlayer *pPlayer, const char *pOldPassword, const char *pNewPassword) override;
	void OnChangePassword(class CPlayer *pPlayer) override;
	void OnFailedAccountLogin(class CPlayer *pPlayer, const char *pErrorMsg, const char *pUsername) override;
	void ChatCmdDisplayName(class CPlayer *pPlayer) override;
	void ChatCmdLockName(class CPlayer *pPlayer) override;
	void OnDisplayNameSet(class CPlayer *pPlayer, const char *pDisplayName, const char *pUsername) override;
	void OnNameLocked(class CPlayer *pPlayer, const char *pDisplayName, const char *pUsername, bool IsProtected) override;
	bool IsAccountRatelimited(int ClientId, char *pReason, int ReasonSize) override;
	void OnAccountInfo(int AdminUniqueClientId, const char *pUsername, CAccount *pAccount);
	// AdminUniqueClientId - admin that ran the rcon command acc_displayname
	// pDisplayname - the name that was looked up
	// pUsername - the account that owns it or empty string if nobody owns it
	// GotDeleted - true when the admin passed the delete flag to clear the ownership
	void OnAccountDisplayname(int AdminUniqueClientId, const char *pDisplayname, const char *pUsername, bool GotDeleted);
	void CheckAccountsConfig();
	// returns player pointer or nullptr if none is found
	// of the player that is connected to the server and is
	// logged into the account with the matching username
	CPlayer *GetPlayerByAccountUsername(const char *pUsername);
	// rcon commands
	bool IsAccountRconCmdRatelimited(int ClientId, char *pReason, int ReasonSize) override;
	void RconAccountList(const char *pSearch) override;
	void RconForceSetPassword(int ClientId, const char *pUsername, const char *pPassword) override;
	void RconForceLogout(int ClientId, const char *pUsername) override;
	void RconLockAccount(int ClientId, const char *pUsername) override;
	void RconUnlockAccount(int ClientId, const char *pUsername) override;
	void RconAccountInfo(int ClientId, const char *pUsername) override;
	void RconAccountStatus(int ClientId) override;
	void RconAccountRatelimits(int AdminClientId, int VictimClientId, const char *pCommand) override;
	void ProcessAccountRconCmdResult(CAccountRconCmdResult &Result);

private:
	bool m_InvalidateConnectedIpsCache = true;
	int m_NumConnectedIpsCached = 0;

	// pPlayer is the player whose skin changed
	// not the receiver of the message
	// the message is sent to all 0.7 players that are in clip region
	void SendSkinChangeToAllSixup(protocol7::CNetMsg_Sv_SkinChange *pMsg, CPlayer *pPlayer, bool ApplyNetworkClipping);

public:
	/* UpdateSpawnWeapons
	 *
	 * called when sv_spawn_weapons is updated
	 */
	void UpdateSpawnWeapons(bool Silent, bool Apply) override;
	enum ESpawnWeapons
	{
		SPAWN_WEAPON_LASER,
		SPAWN_WEAPON_GRENADE,
		NUM_SPAWN_WEAPONS
	};
	ESpawnWeapons m_SpawnWeapons;
	ESpawnWeapons GetSpawnWeapons(int ClientId) const { return m_SpawnWeapons; }
	int GetDefaultWeaponBasedOnSpawnWeapons() const;
	void SetSpawnWeapons(class CCharacter *pChr) override;

	void OnUpdateSpectatorVotesConfig() override;

	// Used for sv_punish_freeze_disconnect
	// restore freeze state on reconnect
	// this is used for players trying to bypass
	// getting frozen in fng or by anticamper
	std::vector<NETADDR> m_vFrozenQuitters;
	int64_t m_ReleaseAllFrozenQuittersTick = 0;
	void RestoreFreezeStateOnRejoin(CPlayer *pPlayer);

	bool IsStatTrack(char *pReason = nullptr, int SizeOfReason = 0) override;
	void SaveStatsOnRoundEnd(CPlayer *pPlayer) override;
	void SaveStatsOnDisconnect(CPlayer *pPlayer) override;
	void LoadNewPlayerNameData(class CPlayer *pPlayer) override;
	void OnLoadedNameStats(const CSqlStatsPlayer *pStatsOrNullptr, const char *pName, class CPlayer *pPlayer) override;

	/*
		m_pExtraColumns

		Should be allocated in the gamemmodes constructor and will be freed by the base constructor.
		It holds a few methods that describe the extension of the base database layout.
		If a gamemode needs more columns it can implement one. Otherwise it will be a nullptr which is fine.

		Checkout gctf/gctf.h gctf/gctf.cpp and gctf/sql_columns.h for an example
	*/
	CExtraColumns *m_pExtraColumns = nullptr;

	std::vector<CIpRatelimit> m_vIpRatelimits;

	/*******************
	 * generic helpers *
	 *******************/

	void Anticamper();
	void ApplyVanillaDamage(int &Dmg, int From, int Weapon, CCharacter *pCharacter) override;

	// displays fng styled laser text points in the world
	void MakeTextPoints(vec2 Pos, int Points, int Seconds, CClientMask Mask, ETextType TextType = ETextType::LASER) const;

	// plays the satisfying hit sound
	// that is used in teeworlds when a projectile causes damage
	// in ddnet-insta it is used the same way in CTF/DM
	// but also for instagib weapons
	//
	// the sound name is SOUND_HIT
	// and it is only audible to the player who caused the damage
	// and to the spectators of that player
	void DoDamageHitSound(int KillerId);

	// play the flag capture sound for spike kills
	// call this on kill
	//
	// the sound name is SOUND_CTF_CAPTURE
	// when sv_spike_sound is 1 play for the killer and victim
	// when sv_spike_sound is 2 play for everyone nearby
	void DoSpikeKillSound(int VictimId, int KillerId);

	// cached amount of unique ips
	int NumConnectedIps();

	// returns the amount of tee's that are not spectators
	int NumActivePlayers();

	// returns the amount of players that currently have a tee in the world
	int NumAlivePlayers();

	// returns the amount of players that currently are dead and forced
	// to spectators waiting to join again
	int NumDeadSpecPlayers();

	// different than NumAlivePlayers()
	// it does check m_IsDead which is set in OnCharacterDeath
	// instead of checking the character which only gets destroyed
	// after OnCharacterDeath
	//
	// needed for the wincheck in zcatch to get triggered on kill
	int NumNonDeadActivePlayers();

	// returns the client id of the player with the highest
	// killing spree (active spree not high score)
	// returns -1 if nobody made a kill since spawning
	int GetHighestSpreeClientId();

	// get the lowest client id that has a tee in the world
	// returns -1 if no player is alive
	int GetFirstAlivePlayerId();

	// kills the tee of all connected players
	//
	// WARNING: this instantly deletes the character pointer!
	//          if this is called during a character tick it will cause use after free!
	//          Within a character tick you have to use CCharacter::Die instead of CPlayer::KillCharacter
	//          rule of thumb is that all controller methods that get passed a character pointer
	//          are in a character tick. In those you should never call this method!
	void KillAllPlayers();

	void AddSpree(CPlayer *pPlayer);
	void EndSpree(CPlayer *pPlayer, CPlayer *pKiller);

	// returns player pointer or nullptr if none is found
	// UniqueId unlike regular ClientIds are not reused
	// they start at one and get incremented for every new player that gets created
	CPlayer *GetPlayerByUniqueId(uint32_t UniqueId);

	size_t m_LastMysteryLine = -1;
	const char *GetMysteryRoundLine();
};
#endif
