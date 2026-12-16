#ifndef INSTA_SERVER_PLAYER_H
#define INSTA_SERVER_PLAYER_H
#undef INSTA_SERVER_PLAYER_H
// hack for headerguard linter
#endif

#ifndef IN_CLASS_PLAYER

#include <base/vmath.h>

#include <insta/server/db/stats.h>
#include <insta/server/enums.h>
#include <insta/server/ip_storage.h>
#include <insta/server/round_stats_player.h>
#include <insta/server/skin_info_manager.h>
#include <insta/server/sql_stats_player.h>
#include <insta/server/structs.h>

#include <optional>
#include <vector>

// player object
class CPlayer
{
	int m_Team; // hack for IDEs
#endif // IN_CLASS_PLAYER

public:
	void InstagibTick();
	void InitIpStorage();

	void RainbowTick();
	void Rainbow(bool Activate);
	bool HasRainbow() const { return m_Rainbow; }

private:
	// players skin changes colors
	//
	// it is a player variable but rainbow
	// will be removed on death
	bool m_Rainbow = false;

	int m_RainbowColor = 0;

public:
	std::optional<CIpStorage> m_IpStorage;

	void ProcessStatsResult(CInstaSqlResult &Result);
	void ProcessLoadStatsResult(CLoadStatsSqlResult &Result);
	void ProcessAccountResult(CAccountPlayerResult &Result);

	int m_SentWarmupAlerts = 0;
	void WarmupAlert();
	const char *GetTeamStr() const;

	// The type of score that will be snapped to this player
	// and displayed in the scoreboard
	// it is determined by the sv_display_score config and /score chat command
	// and used by the GetDisplayScore gamecontroller method
	EDisplayScore m_DisplayScore = EDisplayScore::POINTS;

	// this used to be a ddnet variable but it got removed there
	// so now it is a ddnet-insta specific variable
	//
	// This used to be a ddnet ver
	// This used to be a ddnet variable but it got removed there.
	// In ddnet-insta it is only used for score points.
	// Not for ddrace race times.
	// You can get the race time like this `std::optional<float> Score = GameServer()->Score()->PlayerData(ClientId)->m_BestTime;`
	int m_Score = 0;

	/*******************************************************************
	 * zCatch                                                          *
	 *******************************************************************/

	// used only for zcatch! do not use anywhere else.
	// the name is misleading
	// it will not be set on every spawn
	// only on spawns during active zcatch rounds
	// if it is a release game the value will be unset
	std::optional<int> m_AliveSinceTick = std::nullopt;

	// used only for zcatch! do not use anywhere else.
	// the name is misleading
	// it will not be set on every death
	// only on deaths during active zcatch rounds
	// if it is a release game the value will be unset
	std::optional<int> m_DeadSinceTick = std::nullopt;

	// Will be -1 when the player is alive
	// or killed by the world or other things
	int m_KillerId = -1;

	// never call this method use DoTeamChange() instead
	// otherwise the m_aTeamSize goes out of sync
	// and the in game slots break
	void SetTeamSpoofed(int Team, bool DoChatMsg = false);

	// never call this method use DoTeamChange() instead
	// otherwise the m_aTeamSize goes out of sync
	// and the in game slots break
	void SetTeamNoKill(int Team, bool DoChatMsg = false);

	// try to avoid using that method because it is hacky
	void SetTeamRaw(int Team);

	// avoid this method at all times
	// it is a raw setter for m_Team
	// you should use at least ``SetTeamRaw()`` instead
	// which updates the correct team member counts
	// this method should only be needed in hacky scenarios
	// and will likely cause bugs
	void SetTeamRawAndUnsafe(int Team) { m_Team = Team; }

	// WARNING: only use this if you really know what you are doing
	//
	// in 99% of the cases you should use GetCharacter() instead!
	// This method is only for edge cases when you really need
	// a dead character.
	// This can be used to get the information about a tee that
	// already died in that tick and is technically already invalid.
	// But the character pointer still holds the values.
	//
	// This is used in ddnet-insta for the edge case where a player
	// landed a hammer hit in the tick they died.
	// To fully apply the hammer hit effect we still need information
	// about the now dead character.
	// See https://github.com/ddnet-insta/ddnet-insta/issues/313
	CCharacter *GetCharacterDeadOrAlive() { return m_pCharacter; }

	// dead players can not respawn
	// will be used like m_RespawnDisabled in 0.7
	bool m_IsDead = false;
	bool m_GotRespawnInfo = false;

	// team the player was on when CDeadSpecController::KillPlayer() killed them
	// used to respawn them back on their team on round end (e.g. ltsblock)
	int m_TeamBeforeDeath = TEAM_GAME;

	std::vector<int> m_vVictimIds;

	// kills made in zCatch that give reward points
	// if the player wins
	//
	// it includes players that left the game so it might be more than m_vVictimIds.size()
	// and it does not include players that were released so it is more than m_Spree
	int m_KillsThatCount = 0;

	// debug broadcast with current game state
	bool m_GameStateBroadcast;

	// Data class for delayed team change.
	// The team change is forced by the server and has to happen.
	class CForceTeam
	{
	public:
		// if set to a value greater than 0
		// if will move *this* player to the given team
		// as soon as Server()->Tick() is greater than this value.
		int m_Tick = 0;

		// Should be TEAM_RED, TEAM_BLUE or TEAM_SPECTATORS
		int m_Team = 0;

		// Should be a valid client id or SPEC_FREEVIEW
		int m_SpectatorId = 0;
	};

	// Force *this* player to a different team with a delay
	// See also `m_RequestedTeam` for user requested pending team changes.
	CForceTeam m_ForceTeam;

	class CRequestedTeam
	{
	public:
		// Should be TEAM_RED, TEAM_BLUE or TEAM_SPECTATORS
		int m_Team = 0;
	};

	// Pending team change requested by the user but currently blocked by the server.
	// Will be executed at a later point in time or aborted.
	// See also `m_ForceTeam` for time delayed team moves forced by the server.
	std::optional<CRequestedTeam> m_RequestedTeam = std::nullopt;

	/*******************************************************************
	 * teeworlds core logic                                            *
	 *******************************************************************/
	int m_RespawnTick;
	bool m_IsReadyToEnter; // 0.7 ready change
	bool m_IsReadyToPlay; // 0.7 ready change
	bool m_DeadSpecMode; // 0.7 dead players

	/*******************************************************************
	 * fng                                                             *
	 *******************************************************************/
	// see also m_LastToucher
	int m_OriginalFreezerId = -1;

	int m_Multi = 1;

	int64_t m_LastKillTime = 0;
	int64_t HandleMulti();

	/*******************************************************************
	 * shared                                                          *
	 *******************************************************************/
	// anticamper
	bool m_SentCampMsg;
	int m_CampTick;
	vec2 m_CampPos;

	// amount of seconds to freeze on next spawn
	// used for sv_punish_freeze_disconnect
	// useful for fng and modes with anticamper
	std::optional<CFreezeOnSpawn> m_FreezeOnSpawn = std::nullopt;

	// Freezes this player on the next spawn once.
	// The passed message will be shown in public chat once the player spawns.
	// If there is already a longer freeze pending it will not be overwritten.
	[[gnu::format(printf, 3, 4)]] void FreezeOnSpawn(int Seconds, const char *pPublicChatMsg = nullptr, ...);

	// fng and block
	// track the enemy that last interacted with this tee
	// touches from team mates remove the last toucher
	// this is used to know who to set as killer when
	// a player dies in the world
	// for example selfkill in freeze in block
	// spikes in fly or fng
	std::optional<CLastToucher> m_LastToucher;

	// Marks *this* player to be touched by *ClientId*
	// using *Weapon*
	// That is used for tracking fly and block kills.
	void UpdateLastToucher(int ClientId, int Weapon);

	// Has to be called on tick to work.
	// Resets the information about anyone having
	// touched *this* player. That is used for tracking
	// fly and block kills.
	void ResetLastToucherAfterSeconds(int Seconds);

	// resets all m_LastToucher states of OTHER players
	// where the last toucher is **this** player
	// does NOT reset m_LastToucher on **this**
	//
	// used for team switches
	void ResetOwnLastTouchOnAllOtherPlayers();

	// Will also be set if spree chat messages are turned off
	// this is the current spree
	// not to be confused with m_Stats.m_BestSpree which is the highscore
	// it is only incremented if stat track is on (enough players connected)
	int m_Spree = 0;

	// it will only be incremented if stat track is off (not enough players connected)
	int m_UntrackedSpree = 0;

	// all metrics in m_Stats are protected by anti farm
	// and might not be incremented if not enough players are connected
	// see CPlayer::m_RoundStats for stats that are always counted
	CSqlStatsPlayer m_Stats;

	// The `m_Stats` of all previous rounds without the current round.
	// A session is the entire time one player is connected.
	// Before reading its value you probably want to merge it with `m_Stats`
	// first to get the live data.
	//
	// The stats are protected by anti farm.
	//
	// See also:
	// - `m_RoundStats`
	// - `m_Stats`
	// - `m_SavedStats`
	CSqlStatsPlayer m_SessionStats;

	// these are the all time stats of that player
	// loaded from the database
	// they should not be written to
	// new stats should be written to m_Stats
	// the m_SavedStats are used to display all time stats in the scoreboard
	//
	// they should never be used as source of truth for all time stats
	// because they are not synced live
	// neither for the currently connected player
	// and especially not for players connected on other servers with the same name
	// if you need the correct up to date stats of a players name you have to do a new db request
	CSqlStatsPlayer m_SavedStats;

	// stats that are reset on round end and are always tracked
	// no anti farm protection and not saved to database
	// see m_Stats and m_SavedStats for stats that get saved
	CRoundStatsPlayer m_RoundStats;

	// you should probably check m_Account.IsLoggedIn()
	// before accessing values
	CAccount m_Account;

	// currently active unterminated killing spree
	int Spree() const { return m_Spree; }

	// kills made in current round
	int Kills() const { return m_Stats.m_Kills; }

	// deaths from the current round
	int Deaths() const { return m_Stats.m_Deaths; }

	void AddKill() { AddKills(1); }
	void AddDeath() { AddDeaths(1); }
	void AddKills(int Amount);
	void AddDeaths(int Amount);

	// resets round stats and sql stats
	void ResetStats();

	// This result is for user requests such as showing stats
	// with chat commands like /statsall if a previous query is still
	// running any new chat command will be ignored silently
	std::shared_ptr<CInstaSqlResult> m_StatsQueryResult;

	// This result is only used for loading *this* players stats based on the current name.
	// This is triggered on join and rename. And should never fail because these stats
	// power essential core logic.
	//
	// It will override the old request if it is still pending when a new name change happens.
	// This way we never get ratelimited and always a stats result for the most recent name.
	std::shared_ptr<CLoadStatsSqlResult> m_LoadStatsQueryResult;

	std::shared_ptr<CInstaSqlResult> m_FastcapQueryResult;
	std::shared_ptr<CAccountPlayerResult> m_AccountQueryResult;
	std::shared_ptr<CAccountManagementResult> m_AccountLogoutQueryResult;
	std::shared_ptr<CCheckNameClaimResult> m_CheckClaimNameQueryResult;

	CDisplayName m_DisplayName;

	// If sv_ignore_kills_before_race_start is set to 1
	// only kills during or after the ddrace race do count.
	// This counter tracks how many kills were made that did
	// not cause any stats to be tracked or points to be gained.
	// To warn the players that their current gameplay is not being
	// rewarded and that they should probably move to the start line
	// https://github.com/ddnet-insta/ddnet-insta/issues/656
	int m_NumIgnoredKillsBeforeRaceStart = 0;

	/*
		m_HasGhostCharInGame

		when the game starts for the first time
		and then a countdown starts there are no characters in game yet
		because they had no time to spawn

		but when the game reloads and tees were in game.
		those clients do not receive a new snap and still can see their tee.
		so their scoreboard is not forced on them.

		This variable marks those in game tees
	*/
	bool m_HasGhostCharInGame;

	/*
		m_IsFakeDeadSpec

		Marks players who are sent to the client as dead specs
		but in reality are real spectators.

		This is used to enable sv_spectator_votes for 0.7
		So the 0.7 clients think they are in game but in reality they are not.
	*/
	bool m_IsFakeDeadSpec = false;
	int64_t m_LastReadyChangeTick;
	void IncrementScore() { AddScore(1); }
	void DecrementScore() { AddScore(-1); }
	void AddScore(int Score);

	// how many ticks this player sent the
	// PLAYERFLAG_CHATTING that displays the chat bubble to others
	int m_TicksSpentChatting = 0;

	// tracks if this player already got pinged in chat
	// at least once by others
	// this is used to unlock the chat for these players
	// if there is a initial chat delay
	// because automated spam bots are usually not greeted
	// and greeted players want to respond instantly
	bool m_GotPingedInChat = false;

	// if there is a anti chat spam filter active such as
	// sv_require_chat_flag_to_chat
	// then this boolean tracks players that got verified
	// to be able to use the chat
	//
	// players can also chat if the `m_GotPingedInChat` is set
	// or `m_TicksSpentChatting` is high enough
	//
	// and this boolean is for all remaining edge cases where players
	// got whitelisted because of some action they did
	// for now this is used to make sure
	// players who joined after the server was empty
	// or players who were there before a map reload
	// get whitelisted
	bool m_VerifiedForChat = false;

	// Similar to ddnets IsAfk()
	// but with a much shorter timer
	// this is used to quickly detect if someone
	// goes afk during a high pace non casual game
	bool m_IsCompetitiveAfk = false;

	// similar to ddnets m_JoinTick
	// but uses time instead of tick
	// so it also works when the world is paused
	//
	// gets reset on reload and map changes
	// if you need original very first join time see m_FirstJoinTime
	int64_t m_JoinTime = 0;

	// similar to ddnets m_JoinTick
	// but uses time instead of tick
	// so it also works when the world is paused
	//
	// it also gets persisted across map changes
	// and reloads
	//
	// if you need the last creation of the player see m_JoinTime
	int64_t m_FirstJoinTime = 0;

	// used for balancing
	// to figure out which players score the least
	int m_ScoreStartTick = 0;

	bool m_IsBomb = false;
	int m_ToBombTick = 0;

	CSkinInfoManager m_SkinInfoManager;

	int m_DeathsPerSeconds = 0;
	CSaveTee *m_pTrainSave;

	//hide and seek
	int m_HideTime = 0;
	bool m_Hidden = false;
	bool m_Seeker = false;

	int m_LastUseAbilityTick = 0;
	int m_AbilityCoolDown = 30;

	// needed for clang to avoid redundant access specifier
private:
#ifndef IN_CLASS_PLAYER
};
#endif
