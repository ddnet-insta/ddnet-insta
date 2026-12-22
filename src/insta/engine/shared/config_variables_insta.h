// This file can be included several times.

#ifndef MACRO_CONFIG_INT
#error "The config macros must be defined"
// This helps IDEs properly syntax highlight the uses of the macro below.
#define MACRO_CONFIG_INT(Name, ScriptName, Def, Min, Max, Save, Desc) ;
#define MACRO_CONFIG_COL(Name, ScriptName, Def, Save, Desc) ;
#define MACRO_CONFIG_STR(Name, ScriptName, Len, Def, Save, Desc) ;
#endif

//hide and seek
MACRO_CONFIG_INT(SvNumSeekers, sv_num_seeker, 1, 0, 63, CFGFLAG_SERVER, "Number a seekers in game")
MACRO_CONFIG_INT(SvRoundTime, sv_round_time, 300, 0, 3600, CFGFLAG_SERVER, "How many time in seconds play one round")
MACRO_CONFIG_INT(SvCountingTime, sv_counting_time, 20, 0, 3600, CFGFLAG_SERVER, "How many time in seconds seeker count before start seek")
MACRO_CONFIG_INT(SvAbilityCoolDown, sv_ability_cool_down, 10, 0, 3600, CFGFLAG_SERVER, "How many time in seconds ability will be restore")
MACRO_CONFIG_INT(SvPickupsCooldown, sv_pickips_cooldown, 25, 0, 3600, CFGFLAG_SERVER, "Cooldown for respawn pickups")
MACRO_CONFIG_STR(SvSeekerSkin, sv_seeker_skin, 64, "wartee", CFGFLAG_SERVER, "Skin name for seeker")
MACRO_CONFIG_STR(SvHiddenSkin, sv_hidden_skin, 64, "ghost", CFGFLAG_SERVER, "Skin name for hidden player")

MACRO_CONFIG_INT(SvSpectatorVotes, sv_spectator_votes, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Allow spectators to vote")
MACRO_CONFIG_INT(SvSpectatorVotesSixup, sv_spectator_votes_sixup, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Allow 0.7 players to vote as spec if sv_spectator_vote is 1 (hacky dead spec)")
MACRO_CONFIG_INT(SvBangCommands, sv_bang_commands, 2, -1, 2, CFGFLAG_SAVE | CFGFLAG_SERVER, "chat cmds like !1vs1 -1=fully gone 0=off with error 1=read only no votes 2=all commands")
MACRO_CONFIG_INT(SvRedirectAndShutdownOnRoundEnd, sv_redirect_and_shutdown_on_round_end, 0, 0, 65535, CFGFLAG_SAVE | CFGFLAG_SERVER, "0=off otherwise it is the port all players will be redirected to on round end")

MACRO_CONFIG_INT(SvCountdownUnpause, sv_countdown_unpause, 0, -1, 1000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Number of seconds to freeze the game in a countdown before match continues after pause")
MACRO_CONFIG_INT(SvCountdownRoundStart, sv_countdown_round_start, 0, -1, 1000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Number of seconds to freeze the game in a countdown before match starts (0 enables only for survival gamemodes, -1 disables)")
MACRO_CONFIG_INT(SvScorelimit, sv_scorelimit, 600, 0, 1000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Score limit (0 disables)")
MACRO_CONFIG_INT(SvTimelimit, sv_timelimit, 0, 0, 1000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Time limit in minutes (0 disables)")
MACRO_CONFIG_INT(SvPlayerReadyMode, sv_player_ready_mode, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "When enabled, players can pause/unpause the game and start the game on warmup via their ready state")
MACRO_CONFIG_INT(SvForceReadyAll, sv_force_ready_all, 0, 0, 60, CFGFLAG_SAVE | CFGFLAG_SERVER, "minutes after which a game will be force unpaused (0=off) related to sv_player_ready_mode")
MACRO_CONFIG_INT(SvStopAndGoChat, sv_stop_and_go_chat, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "pause then game when someone writes 'pause' or 'stop' and start with 'go' or 'start'")
MACRO_CONFIG_INT(SvPowerups, sv_powerups, 1, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Allow powerups like ninja")
MACRO_CONFIG_INT(SvTeambalanceTime, sv_teambalance_time, 0, 0, 1000, CFGFLAG_SAVE | CFGFLAG_SERVER, "How many minutes to wait before autobalancing teams (0=off)")
MACRO_CONFIG_INT(SvTeamdamage, sv_teamdamage, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Team damage")

MACRO_CONFIG_INT(SvTeamScoreSpikeNormal, sv_team_score_normal, 5, 0, 100, CFGFLAG_SERVER, "Points a team receives for grabbing into normal spikes")
MACRO_CONFIG_INT(SvTeamScoreSpikeGold, sv_team_score_gold, 12, 0, 100, CFGFLAG_SERVER, "Points a team receives for grabbing into golden spikes")
MACRO_CONFIG_INT(SvTeamScoreSpikeGreen, sv_team_score_green, 15, 0, 100, CFGFLAG_SERVER, "Points a team receives for grabbing into green spikes")
MACRO_CONFIG_INT(SvTeamScoreSpikePurple, sv_team_score_purple, 18, 0, 100, CFGFLAG_SERVER, "Points a team receives for grabbing into purple spikes")
MACRO_CONFIG_INT(SvTeamScoreSpikeTeam, sv_team_score_team, 10, 0, 100, CFGFLAG_SERVER, "Points a team receives for grabbing into team spikes")

MACRO_CONFIG_INT(SvPlayerScoreSpikeNormal, sv_player_score_normal, 3, 0, 100, CFGFLAG_SERVER, "Points a player receives for grabbing into normal spikes")
MACRO_CONFIG_INT(SvPlayerScoreSpikeGold, sv_player_score_gold, 6, 0, 100, CFGFLAG_SERVER, "Points a player receives for grabbing into golden spikes")
MACRO_CONFIG_INT(SvPlayerScoreSpikeGreen, sv_player_score_green, 8, 0, 100, CFGFLAG_SERVER, "Points a player receives for grabbing into green spikes")
MACRO_CONFIG_INT(SvPlayerScoreSpikePurple, sv_player_score_purple, 10, 0, 100, CFGFLAG_SERVER, "Points a player receives for grabbing into purple spikes")
MACRO_CONFIG_INT(SvPlayerScoreSpikeTeam, sv_player_score_team, 5, 0, 100, CFGFLAG_SERVER, "Points a player receives for grabbing into team spikes")

MACRO_CONFIG_INT(SvWrongSpikeFreeze, sv_wrong_spike_freeze, 10, 0, 30, CFGFLAG_SERVER, "The time, in seconds, a player gets frozen, if he grabbed a frozen opponent into the opponents spikes (0=off, fng only)")
// matches ddnet clients prediction code by default
// https://github.com/ddnet/ddnet/blob/f9df4a85be4ca94ca91057cd447707bcce16fd94/src/game/client/prediction/entities/character.cpp#L334-L346
MACRO_CONFIG_INT(SvHammerScaleX, sv_hammer_scale_x, 320, 1, 1000, CFGFLAG_SERVER, "linearly scale up hammer x power, percentage, for hammering enemies and unfrozen teammates (needs sv_fng_hammer)")
MACRO_CONFIG_INT(SvHammerScaleY, sv_hammer_scale_y, 120, 1, 1000, CFGFLAG_SERVER, "linearly scale up hammer y power, percentage, for hammering enemies and unfrozen teammates (needs sv_fng_hammer)")
MACRO_CONFIG_INT(SvMeltHammerScaleX, sv_melt_hammer_scale_x, 50, 1, 1000, CFGFLAG_SERVER, "linearly scale up hammer x power, percentage, for hammering frozen teammates (needs sv_fng_hammer)")
MACRO_CONFIG_INT(SvMeltHammerScaleY, sv_melt_hammer_scale_y, 50, 1, 1000, CFGFLAG_SERVER, "linearly scale up hammer y power, percentage, for hammering frozen teammates (needs sv_fng_hammer)")
MACRO_CONFIG_INT(SvFngHammer, sv_fng_hammer, 0, 0, 1, CFGFLAG_SERVER, "use sv_hammer_scale_x/y and sv_melt_hammer_scale_x/y tuning for hammer")
MACRO_CONFIG_INT(SvHitFreezeDelay, sv_hit_freeze_delay, 10, 1, 30, CFGFLAG_SERVER, "How many seconds will players remain frozen after being hit with a weapon (only fng)")
MACRO_CONFIG_INT(SvSpikeSound, sv_spike_sound, 2, 0, 2, CFGFLAG_SERVER, "Play flag capture sound when sacrificing an enemy into the spikes !0.6 only! (0=off/1=only the killer and the victim/2=everyone near the victim)")
MACRO_CONFIG_INT(SvTextPoints, sv_text_points, 1, 0, 2, CFGFLAG_SERVER, "display text in the world on scoring (only fng for now. 1: laser, 2: projectile)")
MACRO_CONFIG_INT(SvTextPointsDelay, sv_text_points_delay, 3, 1, 60, CFGFLAG_SERVER, "Timer until text disappears in seconds (only fng for now)")
MACRO_CONFIG_INT(SvAnnounceSteals, sv_announce_steals, 1, 0, 1, CFGFLAG_SERVER, "show in chat when someone stole a kill (only fng for now)")

MACRO_CONFIG_INT(SvPerWeaponReload, sv_per_weapon_reload, 0, 0, 1, CFGFLAG_SERVER, "Reload every weapon individually (no delay for switching weapons)")
MACRO_CONFIG_INT(SvGrenadeAmmoRegen, sv_grenade_ammo_regen, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Activate or deactivate grenade ammo regeneration in general")
MACRO_CONFIG_INT(SvGrenadeAmmoRegenTime, sv_grenade_ammo_regen_time, 128, 1, 9000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Grenade ammo regeneration time in milliseconds")
MACRO_CONFIG_INT(SvGrenadeAmmoRegenNum, sv_grenade_ammo_regen_num, 6, 1, 10, CFGFLAG_SAVE | CFGFLAG_SERVER, "Maximum number of grenades if ammo regeneration on")
MACRO_CONFIG_INT(SvGrenadeAmmoRegenSpeedNade, sv_grenade_ammo_regen_speed, 1, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Give grenades back that push own player")
MACRO_CONFIG_INT(SvGrenadeAmmoRegenOnKill, sv_grenade_ammo_regen_on_kill, 2, 0, 2, CFGFLAG_SAVE | CFGFLAG_SERVER, "Refill nades on kill (0=off, 1=1, 2=all)")
MACRO_CONFIG_INT(SvGrenadeAmmoRegenResetOnFire, sv_grenade_ammo_regen_reset_on_fire, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Reset regen time if shot is fired")
MACRO_CONFIG_INT(SvSprayprotection, sv_sprayprotection, 0, 0, 1, CFGFLAG_SERVER, "Spray protection")
MACRO_CONFIG_INT(SvOnlyHookKills, sv_only_hook_kills, 0, 0, 1, CFGFLAG_SERVER, "Only count kills when enemy is hooked")
MACRO_CONFIG_INT(SvOnlyWallshotKills, sv_only_wallshot_kills, 0, 0, 1, CFGFLAG_SERVER, "Only count kills when enemy is wallshotted (needs laser)")
MACRO_CONFIG_INT(SvKillHook, sv_kill_hook, 0, 0, 1, CFGFLAG_SERVER, "Hook kills")
MACRO_CONFIG_INT(SvKillingspreeKills, sv_killingspree_kills, 0, 0, 20, CFGFLAG_SERVER, "How many kills are needed to be on a killing-spree (0=off)")
MACRO_CONFIG_INT(SvKillingspreeResetOnRoundEnd, sv_killingspree_reset_on_round_end, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "0=allow spreeing across games 1=end spree on round end")
MACRO_CONFIG_INT(SvDamageNeededForKill, sv_damage_needed_for_kill, 4, 0, 5, CFGFLAG_SERVER, "Grenade damage needed to kill in instagib modes")
MACRO_CONFIG_INT(SvSwapFlags, sv_swap_flags, 0, 0, 1, CFGFLAG_SERVER, "swap blue and red flag spawns in ctf modes")
MACRO_CONFIG_INT(SvAllowZoom, sv_allow_zoom, 0, 0, 1, CFGFLAG_SERVER, "allow ddnet clients to use the client side zoom feature")
MACRO_CONFIG_INT(SvStrictSnapDistance, sv_strict_snap_distance, 1, 0, 1, CFGFLAG_SERVER, "only send players close by (helps against zoom cheats)")
MACRO_CONFIG_STR(SvSpawnWeapons, sv_spawn_weapons, 900, "grenade", CFGFLAG_SERVER, "possible values: grenade, laser")
MACRO_CONFIG_INT(SvAnticamper, sv_anticamper, 0, 0, 1, CFGFLAG_SERVER, "Toggle to enable/disable Anticamper")
MACRO_CONFIG_INT(SvAnticamperFreeze, sv_anticamper_freeze, 7, 0, 15, CFGFLAG_SERVER, "If a player should freeze on camping (and how long) or die")
MACRO_CONFIG_INT(SvAnticamperTime, sv_anticamper_time, 10, 5, 120, CFGFLAG_SERVER, "How long to wait till the player dies/freezes")
MACRO_CONFIG_INT(SvAnticamperRange, sv_anticamper_range, 200, 0, 1000, CFGFLAG_SERVER, "Distance how far away the player must move to escape anticamper")
MACRO_CONFIG_INT(SvReleaseGame, sv_release_game, 0, 0, 1, CFGFLAG_SERVER, "auto release on kill (only affects sv_gametype zCatch)")
MACRO_CONFIG_STR(SvZcatchColors, sv_zcatch_colors, 512, "teetime", CFGFLAG_SERVER, "Color scheme for zCatch options: teetime, savander")
MACRO_CONFIG_INT(SvZcatchRequireMultipleIpsToStart, sv_zcatch_require_multiple_ips_to_start, 0, 0, 1, CFGFLAG_SERVER, "only start games if 5 or more different ips are connected")
MACRO_CONFIG_INT(SvRespawnProtectionMs, sv_respawn_protection_ms, 0, 0, 999999999, CFGFLAG_SERVER, "Delay in milliseconds a tee can not damage or get damaged after spawning")
MACRO_CONFIG_INT(SvDropFlagOnSelfkill, sv_drop_flag_on_selfkill, 0, 0, 1, CFGFLAG_SERVER, "drop flag on selfkill (activates chat cmd '/drop flag')")
MACRO_CONFIG_INT(SvDropFlagOnVote, sv_drop_flag_on_vote, 0, 0, 1, CFGFLAG_SERVER, "drop flag on vote yes (activates chat cmd '/drop flag')")
MACRO_CONFIG_INT(SvLaserReloadTimeOnHit, sv_laser_reload_time_on_hit, 0, 0, 500, CFGFLAG_SERVER, "0=default/off ticks it takes to shoot again after a shot was hit (see also sv_fast_hit_full_auto)")
MACRO_CONFIG_INT(SvFastHitFullAuto, sv_fast_hit_full_auto, 0, 0, 1, CFGFLAG_SERVER, "require fire button repress when sv_laser_reload_time_on_hit is set")
MACRO_CONFIG_INT(SvPunishFreezeDisconnect, sv_punish_freeze_disconnect, 1, 0, 1, CFGFLAG_SERVER, "freeze player for 20 seconds on rejoin when leaving server while being frozen")
MACRO_CONFIG_INT(SvFreezeOnSpawn, sv_freeze_on_spawn, 0, 0, 60, CFGFLAG_SERVER, "freeze all players for x seconds after every respawn")
MACRO_CONFIG_STR(SvDisplayScore, sv_display_score, 512, "round_points", CFGFLAG_SERVER, "values: points, round_points, spree, current_spree, win_points, wins, kills, round_kills")
MACRO_CONFIG_INT(SvSelfDamageRespawnDelayMs, sv_self_damage_respawn_delay_ms, 500, 0, 10000, CFGFLAG_SERVER, "time in milliseconds it takes to respawn after dying by self damage")
MACRO_CONFIG_INT(SvSelfKillRespawnDelayMs, sv_self_kill_respawn_delay_ms, 3000, 0, 10000, CFGFLAG_SERVER, "time in milliseconds it takes to respawn after sending kill bind")
MACRO_CONFIG_INT(SvEnemyKillRespawnDelayMs, sv_enemy_kill_respawn_delay_ms, 500, 0, 10000, CFGFLAG_SERVER, "time in milliseconds it takes to respawn after getting killed by enemies")
MACRO_CONFIG_INT(SvWorldKillRespawnDelayMs, sv_world_kill_respawn_delay_ms, 500, 0, 10000, CFGFLAG_SERVER, "time in milliseconds it takes to respawn after touching a deathtile")
MACRO_CONFIG_INT(SvGameKillRespawnDelayMs, sv_game_kill_respawn_delay_ms, 500, 0, 10000, CFGFLAG_SERVER, "time in milliseconds it takes to respawn after team change, round start and so on")

// clang-format off
/*

sv_chat_ratelimit_long_messages

12 is the magic max size of team call binds
TODO: count characters not size because 🅷🅴🅻🅿 is longer than 12 chars

         0123456789
1234567891111111111
           |
top        |
bottom     |
help!      |
come base  |
need help  |

*/
// clang-format on
MACRO_CONFIG_INT(SvChatRatelimitLongMessages, sv_chat_ratelimit_long_messages, 1, 0, 1, CFGFLAG_SERVER, "Needs sv_spamprotection 0 (0=off, 1=only messages longer than 12 chars are limited)")
MACRO_CONFIG_INT(SvChatRatelimitSpectators, sv_chat_ratelimit_spectators, 1, 0, 1, CFGFLAG_SERVER, "Needs sv_spamprotection 0 (0=off, 1=specs have slow chat)")
MACRO_CONFIG_INT(SvChatRatelimitPublicChat, sv_chat_ratelimit_public_chat, 1, 0, 1, CFGFLAG_SERVER, "Needs sv_spamprotection 0 (0=off, 1=non team chat is slow)")
MACRO_CONFIG_INT(SvChatRatelimitNonCalls, sv_chat_ratelimit_non_calls, 1, 0, 1, CFGFLAG_SERVER, "Needs sv_spamprotection 0 (0=off, 1=ratelimit all but call binds such as 'help')")
MACRO_CONFIG_INT(SvChatRatelimitSpam, sv_chat_ratelimit_spam, 1, 0, 1, CFGFLAG_SERVER, "Needs sv_spamprotection 0 (0=off, 1=ratelimit chat detected as spam)")
MACRO_CONFIG_INT(SvChatRatelimitDebug, sv_chat_ratelimit_debug, 0, 0, 1, CFGFLAG_SERVER, "Logs which of the ratelimits kicked in")
MACRO_CONFIG_INT(SvRequireChatFlagToChat, sv_require_chat_flag_to_chat, 0, 0, 1, CFGFLAG_SERVER, "clients have to send playerflag chat to use public chat (commands are unrelated)")

// is sv_always_track_stats for debugging only or is this a useful feature?
MACRO_CONFIG_INT(SvAlwaysTrackStats, sv_always_track_stats, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Track stats no matter how many players are online")
MACRO_CONFIG_INT(SvIgnoreKillsBeforeRaceStart, sv_ignore_kills_before_race_start, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Hide kills from feed and reward no points if the involved players did not touch the start line yet")
MACRO_CONFIG_INT(SvAccounts, sv_accounts, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "See /register and /login chat commands")
MACRO_CONFIG_INT(SvMinPasswordLen, sv_min_password_len, 3, 3, 16, CFGFLAG_SAVE | CFGFLAG_SERVER, "Minimum password length for accounts (used by /register cmd)")
MACRO_CONFIG_INT(SvClaimableNames, sv_claimable_names, 0, 0, 2, CFGFLAG_SAVE | CFGFLAG_SERVER, "0=off 1=lock claimed names but no /claimname cmd 2=fully on")
MACRO_CONFIG_INT(SvPointsNeededToRegister, sv_points_needed_to_register, 0, 0, 5000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Amount of round points needed to be able to /register an account (anti spam)")
MACRO_CONFIG_INT(SvJoinRegisterDelay, sv_join_register_delay, 5, 0, 5000, CFGFLAG_SAVE | CFGFLAG_SERVER, "Delay in seconds after join before one can /register an account (anti spam)")
MACRO_CONFIG_INT(SvDebugCatch, sv_debug_catch, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Debug zCatch ticks caught and in game")
MACRO_CONFIG_INT(SvDebugStats, sv_debug_stats, 0, 0, 2, CFGFLAG_SAVE | CFGFLAG_SERVER, "Verbose logging for the SQL player stats")
MACRO_CONFIG_INT(SvDebugAccounts, sv_debug_accounts, 0, 0, 2, CFGFLAG_SAVE | CFGFLAG_SERVER, "Verbose logging for the account system")
MACRO_CONFIG_INT(SvVoteCheckboxes, sv_vote_checkboxes, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Fill [ ] checkbox in vote name if the config is already set")
MACRO_CONFIG_INT(SvHideAdmins, sv_hide_admins, 0, 0, 1, CFGFLAG_SAVE | CFGFLAG_SERVER, "Only send admin status to other authed players")
MACRO_CONFIG_INT(SvShowSettingsMotd, sv_show_settings_motd, 1, 0, 1, CFGFLAG_SERVER, "Show insta game settings in motd on join")
MACRO_CONFIG_INT(SvUnstackChat, sv_unstack_chat, 1, 0, 1, CFGFLAG_SERVER, "Revert ddnet clients duplicated chat message stacking")
MACRO_CONFIG_INT(SvCasualRounds, sv_casual_rounds, 1, 0, 1, CFGFLAG_SERVER, "1=start rounds automatically, 0=require restart vote to properly start game")
MACRO_CONFIG_INT(SvAllowDDRaceTeamChange, sv_allow_ddr_team_change, 1, 0, 1, CFGFLAG_SERVER, "enable or disable /team chat command but does not affect set_team_ddr rcon command")
MACRO_CONFIG_INT(SvAllowTeamChange, sv_allow_team_change, 1, 0, 1, CFGFLAG_SERVER, "allow players to switch teams for example from red to blue or to spectators")
MACRO_CONFIG_INT(SvAllowTeamChangeDuringPause, sv_allow_team_change_during_pause, 1, 0, 1, CFGFLAG_SERVER, "allow players to join the game or spectators during pause")
MACRO_CONFIG_INT(SvAllowSelfkill, sv_allow_selfkill, 1, 0, 1, CFGFLAG_SERVER, "if set to 0 selfkills and the /kill command will be blocked")
MACRO_CONFIG_INT(SvTournament, sv_tournament, 0, 0, 1, CFGFLAG_SERVER, "Print messages saying tournament is running. No other effects.")
MACRO_CONFIG_STR(SvTournamentWelcomeChat, sv_tournament_welcome_chat, 900, "", CFGFLAG_SERVER, "Chat message shown in chat on join when sv_tournament is 1")
MACRO_CONFIG_INT(SvTournamentChat, sv_tournament_chat, 0, 0, 2, CFGFLAG_SERVER, "0=off, 1=Spectators can not public chat, 2=Nobody can public chat")
MACRO_CONFIG_INT(SvTournamentChatSmart, sv_tournament_chat_smart, 0, 0, 1, CFGFLAG_SERVER, "Turns sv_tournament_chat on on restart and off on round end")
MACRO_CONFIG_INT(SvTournamentJoinMsgs, sv_tournament_join_msgs, 0, 0, 2, CFGFLAG_SERVER, "Hide join/leave of spectators in chat !0.6 only for now! (0=off,1=hidden,2=shown for specs)")
MACRO_CONFIG_STR(SvRoundStatsDiscordWebhooks, sv_round_stats_discord_webhooks, 512, "", CFGFLAG_SERVER, "If set will post score stats there on round end. Can be a comma separated list.")
MACRO_CONFIG_STR(SvRoundStatsHttpEndpoints, sv_round_stats_http_endpoints, 512, "", CFGFLAG_SERVER, "If set will post score stats there on round end. Can be a comma separated list.")
MACRO_CONFIG_STR(SvRoundStatsOutputFile, sv_round_stats_output_file, 512, "", CFGFLAG_SERVER, "If set will write score stats there on round end")
MACRO_CONFIG_INT(SvRoundStatsFormatDiscord, sv_round_stats_format_discord, 1, 0, 4, CFGFLAG_SERVER, "0=csv 1=psv 2=ascii table 3=markdown table 4=json")
MACRO_CONFIG_INT(SvRoundStatsFormatHttp, sv_round_stats_format_http, 4, 0, 4, CFGFLAG_SERVER, "0=csv 1=psv 2=ascii table 3=markdown table 4=json")
MACRO_CONFIG_INT(SvRoundStatsFormatFile, sv_round_stats_format_file, 1, 0, 4, CFGFLAG_SERVER, "0=csv 1=psv 2=ascii table 3=markdown table 4=json")
MACRO_CONFIG_INT(SvPrintRoundStats, sv_print_round_stats, 0, 0, 1, CFGFLAG_SERVER, "print top players in chat on round end")
MACRO_CONFIG_INT(SvPublishLiveStats, sv_publish_live_stats, 0, 0, 1, CFGFLAG_SERVER, "publish the round stats before the round ends as soon as the score changes")
MACRO_CONFIG_INT(SvLiveStatsInterval, sv_live_stats_interval, 3, 1, 60, CFGFLAG_SERVER, "minimum delay in seconds between stats republish if sv_publish_live_stats is on")
MACRO_CONFIG_STR(SvRaceStatsHttpEndpoints, sv_race_stats_http_endpoints, 512, "", CFGFLAG_SERVER, "publish stats on finish for each player individually")
MACRO_CONFIG_INT(SvClearStatsOnRaceStart, sv_clear_stats_on_race_start, 0, 0, 1, CFGFLAG_SERVER, "Delete players round stats without saving them when touching the start line")
MACRO_CONFIG_INT(SvLogRaceStart, sv_log_race_start, 0, 0, 1, CFGFLAG_SERVER, "Log in console when a player or team starts the race")
MACRO_CONFIG_INT(SvKillTileDestroysBall, sv_kill_tile_destroys_ball, 0, 0, 1, CFGFLAG_SERVER, "Destroy the ball when it touches death tile (only foot)")
MACRO_CONFIG_INT(SvBallBounceFriction, sv_ball_bounce_friction, 50, 0, 100000, CFGFLAG_SERVER, "The ball looses that much speed after a bounce (only foot)")
MACRO_CONFIG_INT(SvBallExplode, sv_ball_explode, 0, 0, 1, CFGFLAG_SERVER, "Should the grenades explode (only foot)")
MACRO_CONFIG_INT(SvBallRespawnDelay, sv_ball_respawn_delay, 4, 0, 1000, CFGFLAG_SERVER, "Respawn time of the ball (only foot)")
MACRO_CONFIG_INT(SvScoreDiff, sv_score_diff, 1, 0, 1000, CFGFLAG_SERVER, "Difference between the team-scores before a team can win (only foot)")
MACRO_CONFIG_INT(SvSuddenDeathScoreDiff, sv_sudden_death_score_diff, 2, 0, 1000, CFGFLAG_SERVER, "Difference between the team-scores before a team can win in sudden death (only foot)")
MACRO_CONFIG_INT(SvSuicidePenalty, sv_suicide_penalty, 1, 0, 1, CFGFLAG_SERVER, "Indicates if score is decremented on suicide")
MACRO_CONFIG_INT(SvFreezeHammer, sv_freeze_hammer, 0, 0, 100000, CFGFLAG_SERVER, "The amount of ticks of freeze inflicted when hitting a player. (0 to disable)")
MACRO_CONFIG_INT(SvBombtagBombsPerPlayer, sv_bombtag_bombs_per_player, 6, 1, 64, CFGFLAG_SERVER, "The amount of bombs that should spawn per X alive players, 1 for everyone except one.")
MACRO_CONFIG_INT(SvBombtagSecondsToExplosion, sv_bombtag_seconds_to_explosion, 15, 0, 100, CFGFLAG_SERVER, "The amount of seconds till the bomb explodes.")
MACRO_CONFIG_INT(SvBombtagMinSecondsToExplosion, sv_bombtag_minimum_seconds_to_explosion, 1, 0, 10, CFGFLAG_SERVER, "The minimum amount of seconds a tee's bomb timer will have after getting bomb.")
MACRO_CONFIG_INT(SvBombtagBombDamage, sv_bombtag_bomb_damage, 1, 0, 100, CFGFLAG_SERVER, "The amount of seconds removed from a bombs timer when hit by someone.")
MACRO_CONFIG_INT(SvBombtagBombWeapon, sv_bombtag_bomb_weapon, 3, 0, 5, CFGFLAG_SERVER, "Which weapon should the bomb be given? 0 - Hammer, 1 - Gun, 2 - Shotgun, 3 - Grenade, 4 - Laser, 5 - Ninja")
MACRO_CONFIG_INT(SvBombtagCollateralDamage, sv_bombtag_collateral_damage, 0, 0, 1, CFGFLAG_SERVER, "Enable collateral damage, exploding bombs will eliminate any tees in a 3 tile radius.")
MACRO_CONFIG_INT(SvMysteryRoundsChance, sv_mystery_rounds_chance, 0, 0, 100, CFGFLAG_SERVER, "The percentage of a mystery round happening! A random line from sv_mysteryrounds_filename will be executed.")
MACRO_CONFIG_STR(SvMysteryRoundsFileName, sv_mystery_rounds_filename, IO_MAX_PATH_LENGTH, "", CFGFLAG_SERVER, "File which contains mystery round commands, one round per line.")
MACRO_CONFIG_STR(SvMysteryRoundsResetFileName, sv_mystery_rounds_reset_filename, IO_MAX_PATH_LENGTH, "", CFGFLAG_SERVER, "File which contains the commands to execute after a mystery round.")
MACRO_CONFIG_INT(SvShuffleOnRoundStart, sv_shuffle_on_round_start, 0, 0, 1, CFGFLAG_SERVER, "Should teams of players be re-assigned each round")
MACRO_CONFIG_INT(SvKillIndicator, sv_kill_indicator, 0, 0, 1, CFGFLAG_SERVER, "Shows the killer that he froze the player(only fng for now)")
MACRO_CONFIG_INT(SvDeathrateThreshold, sv_deathrate_threshold, 5, 0, 30, CFGFLAG_SERVER, "Death frequency threshold per second. If the player dies more often, their saved training checkpoint is removed (0 = disabled)")
MACRO_CONFIG_INT(SvLogCoordsOnDeath, sv_log_coords_on_death, 0, 0, 1, CFGFLAG_SERVER, "Log player coordinates on death to the server console")

MACRO_CONFIG_INT(SvSsh, sv_ssh, 0, 0, 1, CFGFLAG_SERVER, "Enable the ssh server for the remote console")
MACRO_CONFIG_INT(SvSshPort, sv_ssh_port, 2222, 0, 65535, CFGFLAG_SERVER, "The port the ssh server for the remote console will listen on")
MACRO_CONFIG_INT(SvSshPasswordAuthentication, sv_ssh_password_authentication, 1, 0, 1, CFGFLAG_SERVER, "Use 0 to disable clear text passwords and allow only ssh keys to login")
