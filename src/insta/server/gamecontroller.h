#ifndef INSTA_SERVER_GAMECONTROLLER_H
#define INSTA_SERVER_GAMECONTROLLER_H
#undef INSTA_SERVER_GAMECONTROLLER_H
// hack for headerguard linter
#endif

#ifndef IN_CLASS_IGAMECONTROLLER

#include <base/vmath.h>

#include <engine/map.h>
#include <engine/shared/http.h> // ddnet-insta
#include <engine/shared/protocol.h>

#include <generated/protocol.h>
#include <generated/protocol7.h>

#include <game/server/gamecontext.h>
#include <game/server/teams.h>

#include <insta/server/db/insta.h>
#include <insta/server/db/stats.h>
#include <insta/server/enums.h>
#include <insta/server/sql_stats_player.h>
#include <insta/server/structs.h>

struct CScoreLoadBestTimeResult;

class IGameController
{
#endif // IN_CLASS_IGAMECONTROLLER

public:
	//      _     _            _        _           _
	//   __| | __| |_ __   ___| |_     (_)_ __  ___| |_ __ _
	//  / _` |/ _` | '_ \ / _ \ __|____| | '_ \/ __| __/ _` |
	// | (_| | (_| | | | |  __/ ||_____| | | | \__ \ || (_| |
	//  \__,_|\__,_|_| |_|\___|\__|    |_|_| |_|___/\__\__,_|
	//
	//

	/*
		Function: CreateTee
			Call this method to spawn a new tee in the world.
			It is a server controlled tee with no real client connect to it.
			That tee will take up a server slot.

		Arguments:
			pName - The display name of the new tee

		Returns:
			Client Id of the new tee. Or -1 on error.
	*/
	virtual int CreateTee(const char *pName) { return -1; }

	/*
		Function: DropTee
			Counter part to CreateTee()

		Arguments:
			ClientId - Client id returned by CreateTee()
	*/
	virtual void DropTee(int ClientId) {}

	/*
		Function: OnCharacterTakeDamage
			this function was added in ddnet-insta and is a non standard controller method.
			neither ddnet nor teeworlds have this

			WARNING: if you implement a pvp mode and inherit from base pvp this method should
				 ideally not be overridden.
				 Have a look in base_pvp.cpp at `CGameControllerBasePvp::OnCharacterTakeDamage()`
				 how it is implemented.
				 If you want to track any kind of hit use `OnAnyDamage()` instead.
				 If you want to disable damage in some situations use `SkipDamage()` instead.
				 If you want to implement your own damage logic use `OnAppliedDamage()`.
				 Only if you really need something custom you should use
				 `OnCharacterTakeDamage()` but then it should call all the same methods
				 as the base pvp version or some features will break.

		Arguments:
			Force - Reference to force. Set this vector and it will be applied to the target characters velocity
			Dmg - Input and outoput damage that was applied. You can read and write it.
			From - Client Id of the player who dealt the damage
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
			Character - Character that was damaged

		Returns:
			return true to skip ddnet CCharacter::TakeDamage() behavior
			which is applying the force and moving the damaged tee
			it also sets the happy eyes if the Dmg is not zero
	*/
	virtual bool OnCharacterTakeDamage(vec2 &Force, int &Dmg, int &From, int &Weapon, CCharacter &Character) { return false; }

	/*
		Function: OnHookAttachPlayer
			Called once if one player hits a hook on another player.

		Arguments:
			pHookingPlayer - The player who sent the hook input and managed to grab another player.
			pHookedPlayer - The player that got grabbed
	*/
	virtual void OnHookAttachPlayer(class CPlayer *pHookingPlayer, class CPlayer *pHookedPlayer) {}

	/*
		Function: IsPickupEntity
			Helper to check if a `Index` passed to `OnEntity()` is a pickup
			like shield, armor or a weapon.
			This is useful to disable pickups in your gametype.

		Arguments:
			Index - Entity index. For example `ENTITY_ARMOR_1` or `ENTITY_WEAPON_SHOTGUN`

		Returns:
			true - if the given `Index` is a weapon, health or armor pickup
			false - otherwise
	*/
	virtual bool IsPickupEntity(int Index) const;

	/*
		Function: DoesKillCount
			Called when a character dies and checks if the kill should be ignored.
			So the killer is not shown in the kill feed and not rewarded any points.

		Arguments:
			pVictim - The CCharacter that died.
			Killer - The client id of the killer. Can be negative!
			Weapon - What weapon that killed it. Can be -1 for undefined
				weapon when switching team or player suicides.
	*/
	virtual bool DoesKillCount(class CCharacter *pVictim, int Killer, int Weapon);

	/*
		Function: OnCharacterDeathImpl
			Called when a CCharacter in the world dies.
			This contains the full death implementation that in regular ddnet lives
			in the `CCharacter::Die` method. You will most likely never
			have to call or override this method.
			If you want to hook into the death event have a look at
			`IGameController::OnCharacterDeath` instead.
			If you want to change parts of the implementation. Look at which
			methods the implementation calls and override those.

		Arguments:
			pVictim - The CCharacter that died.
			Killer - The client id of the killer. Can be negative!
			Weapon - What weapon that killed it. Can be -1 for undefined
				weapon when switching team or player suicides.
			SendKillMsg - if the kill infomessage for the death event should be sent to clients
	*/
	virtual void OnCharacterDeathImpl(class CCharacter *pVictim, int Killer, int Weapon, bool SendKillMsg);

	/*
		Function: SendDeathInfoMessage
			Called on character death.
			Sends the info message shown in the top right kill feed on the client.

		Arguments:
			pVictim - The CCharacter that died.
			Killer - The client id of the killer. Can be negative!
			Weapon - What weapon that killed it. Can be -1 for undefined
				weapon when switching team or player suicides.
			ModeSpecial - 0 in most cases can hold information if a flagger made a kill or was killed
				      see https://github.com/MilkeeyCat/ddnet_protocol/issues/143 for more details
	*/
	virtual void SendDeathInfoMessage(CCharacter *pVictim, int Killer, int Weapon, int ModeSpecial);

	/*
		Function: SendDeathEvent
			Called on character death.
			Plays the death sound.
			Sends the death effect snap item that will render a bursting tee on the client side.

		Arguments:
			pVictim - The CCharacter that died.
			Killer - The client id of the killer. Can be negative!
			Weapon - What weapon that killed it. Can be -1 for undefined
				weapon when switching team or player suicides.
			ModeSpecial - 0 in most cases can hold information if a flagger made a kill or was killed
				      see https://github.com/MilkeeyCat/ddnet_protocol/issues/143 for more details
	*/
	void SendDeathEvent(CCharacter *pVictim, int Killer, int Weapon);

	/*
		Function: LogKillMessage
			Called on character death.
			Prints a log message to the console about the kill.

		Arguments:
			pVictim - The CCharacter that died.
			Killer - The client id of the killer.
			Weapon - What weapon that killed it. Can be -1 for undefined
				weapon when switching team or player suicides.
			ModeSpecial - 0 in most cases can hold information if a flagger made a kill or was killed
				      see https://github.com/MilkeeyCat/ddnet_protocol/issues/143 for more details
	*/
	virtual void LogKillMessage(class CCharacter *pVictim, int Killer, int Weapon, int ModeSpecial);

	/*
		Function: OnKill
			This method is called when one player kills another (no selfkills or team kills).
			It should be called before the victims character is marked as dead.
			It is similar to OnCharacterTakeDamage() and OnCharacterDeath()
			and is here to stadardize the concept of what a kill is across game types.

			Some modes have kills triggered by death and some triggered by damage.
			Some by both and some by only one of these.

			For example in fng the OnCharacterTakeDamage() is called on laser hit which is never a
			kill only a freeze.
			The real kill comes from a death triggered by the world.

			Modes like block and fly work similar to fng.

			And then there is modes like color catch where shots do not kill a tee in the world
			but conceptually a hit counts as a kill.

			So kill here conceptually stands for whatever the current gametype interprets as
			one player killing another player.

			The base implementation only sets the killers eye emote to happy.
			You can add additional things in here that you want to happen on kill.

		Arguments:
			pVictim - Player that died. Its character should be still alive but might die in this tick (depending on the gametype)
			pKiller - Player that causes the kill. Will never be nullptr. We need a killer for it to count as a kill.
				  Which means this method is not called if the killer left the game and his projectile hits after that.
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
	*/
	virtual void OnKill(class CPlayer *pVictim, class CPlayer *pKiller, int Weapon) {}

	/*
		Function: SkipDamage
			Pure function without side effects to check if a damage will be applied.
			Used to implement all kinds of damage blockers like spawn protection,
			no self or team damage or custom configs such as hook only kills.

			Will be called from OnCharacterTakeDamage()

			You should never set any variables in this method.
			It might be called multiple times per damage.
			If you need a method with side effects that is ensured to
			only be called checkout.

			OnAnyDamage() and OnAppliedDamage()

		Arguments:
			Dmg - Input and outoput damage that was applied. You can read and write it.
			From - Client Id of the player who dealt the damage
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
			Character - Character that was damaged
			ApplyForce - Output boolean if set to false will not apply force to the damaged target

		Returns:
			true - if the damage is skipped
			false - if the damage counts and will be applied
	*/
	virtual bool SkipDamage(int Dmg, int From, int Weapon, const CCharacter *pCharacter, bool &ApplyForce) { return false; }

	/*
		Function: OnAnyDamage
			Side effect only function. That will be called for any damage caused.
			It is only called once per caused damage.
			It is also called for damage that will not be applied.
			So it is also called for team damage even if team damage is off.

			Implement your freeze/unfreeze effect here that would also apply to team mates.
			Implement your custom knock back here.

			But do not actually deal any damage here to the health and armor.
			Also do not kill here!

			If you need only the applied damage checkout OnAppliedDamage()

		Arguments:
			Force - Reference to force. Set this vector and it will be applied to the target characters velocity
			Dmg - Input and outoput damage that was applied. You can read and write it.
			From - Client Id of the player who dealt the damage
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
			Character - Character that was damaged
	*/
	virtual void OnAnyDamage(vec2 &Force, int &Dmg, int &From, int &Weapon, CCharacter *pCharacter) {}

	/*
		Function: OnAppliedDamage
			Side effect only function. That will be called for all actually applied damage.
			It is only called once per caused damage.
			Any blocked damage is excluded such as hitting team mates if friendly
			fire is off.

			If you also need hits that do not cause actual damage checkout OnAnyDamage()

		Arguments:
			Dmg - Input and outoput damage that was applied. You can read and write it.
			From - Client Id of the player who dealt the damage
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
			Character - Character that was damaged
	*/
	virtual void OnAppliedDamage(int &Dmg, int &From, int &Weapon, CCharacter *pCharacter) {}

	/*
		Function: ApplyVanillaDamage
			Creates the damage indicator effect.
			Plays the pain and hit sounds.
			Decreases the armor.
			But DOES NOT DECREASE HEALTH OR KILL.
			You have to apply the remaining Dmg to the characters health.
			It is recommended to use DecreaseHealthAndKill() for that

		Arguments:
			Dmg - Input and outoput damage. It might be decreased if it is self damage or hits armor.
			From - Client Id of the player who dealt the damage
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
			Character - Character that was damaged
	*/
	virtual void ApplyVanillaDamage(int &Dmg, int From, int Weapon, CCharacter *pCharacter) {}

	/*
		Function: DecreaseHealthAndKill
			Responsible for applying the damage.
			Decreases the health based on the damage.
			Does not decrease armor if you want to also decrease armor
			you need to call ApplyVanillaDamage() first.

			Also triggers the death of the victim character if the health goes below 1.

		Arguments:
			Dmg - Damage to be applied
			From - Client Id of the player who dealt the damage
			Weapon - Weapon id that was causing the damage see the WEAPON_* enums
			Character - Character that was damaged

		Returns:
			true - if the character was killed
			false - if the character is still alive
	*/
	virtual bool DecreaseHealthAndKill(int Dmg, int From, int Weapon, CCharacter *pCharacter) { return false; }

	/*
		Function: OnInit
			Will be called at the end of CGameContext::OnInit
			and can be used in addition to the controllers constructor

			Its main use case is running code in a base controller after its child constructor

		Arguments:
			ServerStart - is only true once in the very beginning when the server starts
				      will be false for all the other calls that happen on
				      reload, round end and map change
	*/
	virtual void OnInit(bool ServerStart) {}

	/*
		Function: OnShutdown
			Will be called once in the very end when the server is fully shutting down.
			This is the counter part to ``OnInit(ServerStart = true)`` but not to ``OnInit(ServerStart = false)``

			If you need something that is called on reloads, map changes and so on have a look at
			``OnRoundEnd()``, ``OnRoundStart()`` or use your controllers destructor.
			Or if you need something that is called before every controller destruction but not
			the final one checkout `OnBeforeReload()`
	*/
	virtual void OnShutdown() {}

	/*
		Function: OnBeforeReload
			Will be called before the controller gets destructed.
			You can do cleanup here that has to be done when switching modes or doing a rcon "reload".
			It will not be called on the final shutdown when the server goes fully offline.
			If you need that checkout `OnShutdown()`
	*/
	virtual void OnBeforeReload() {}

	/*
		Function: ForceNetworkClipping
			Will be called on snap. Can be used to force remove entities from the snapshot.
			But can not be used to force add entities to the snapshot.

		Arguments:
			pEntity - entity that will or will not be included in the snapshot
			SnappingClient - ClientId of the player receiving the snapshot
			CheckPos - position of the entity

		Returns:
			true - to not include this entity in the snapshot for SnappingClient
			false - to let the ddnet code decide if clipping happens or not
	*/
	virtual bool ForceNetworkClipping(const CEntity *pEntity, int SnappingClient, vec2 CheckPos) { return false; }

	/*
		Function: ForceNetworkClippingLine
			Will be called on snap. Can be used to force remove entities from the snapshot.
			But can not be used to force add entities to the snapshot.

		Arguments:
			pEntity - entity that will or will not be included in the snapshot
			SnappingClient - ClientId of the player receiving the snapshot
			StartPos - start position of the line the entity is located at
			EndPos - end position of the line the entity is located at

		Returns:
			true - to not include this entity in the snapshot for SnappingClient
			false - to let the ddnet code decide if clipping happens or not
	*/
	virtual bool ForceNetworkClippingLine(const CEntity *pEntity, int SnappingClient, vec2 StartPos, vec2 EndPos) { return false; }

	/*
		Function: OnClientDataPersist
			Will be called before map changes.
			Store your data here that you want to keep across map changes.
			To extended the data struct have a look at the file

			src/game/server/instagib/persistent_client_data.h

			And to load the data again you have to also implement
			OnClientDataRestore()

			See also OnDataPersist() if you want to store more global server state
			instead of player specific data

			WARNING: be careful if you store gametype specific data here.
				 if the server changes gametype at runtime with players connected
				 by running the rcon command "sv_gametype xyz;reload"
				 the data persistence and loading will be handled by two different
				 gametype controllers! So there will be data corruption unless
				 you explicitly handle that case!
				 So adding new data here should ideally be done in the insta core controller
				 or in the core controller of your fork which is used for all modes.

		Arguments:
			pPlayer - the player that is about to be destroyed (read from here)
			pData - the struct that can store the values across map changes (write to this)
	*/
	virtual void OnClientDataPersist(CPlayer *pPlayer, CGameContext::CPersistentClientData *pData) {}

	/*
		Function: OnClientDataRestore
			Counter part to OnClientDataPersist()

			WARNING: see the warning section in OnClientDataPersist()
				 if you override this method and extend it in one gamemode
				 there will be data corruption on gametype change

		Arguments:
			pPlayer - the player that is about to be destroyed (write to this)
			pData - the struct that can store the values across map changes (read from here)
	*/
	virtual void OnClientDataRestore(CPlayer *pPlayer, const CGameContext::CPersistentClientData *pData) {}

	/*
		Function: OnClientDataPersist
			Will be called before map changes.
			Store your data here that you want to keep across map changes.
			To extended the data struct have a look at the file

			src/game/server/instagib/persistent_data.h

			And to load the data again you have to also implement
			OnDataRestore()

			See also OnClientDataPersist() if you want to store player specific data

			WARNING: be careful if you store gametype specific data here.
				 if the server changes gametype at runtime with players connected
				 by running the rcon command "sv_gametype xyz;reload"
				 the data persistence and loading will be handled by two different
				 gametype controllers! So there will be data corruption unless
				 you explicitly handle that case!
				 So adding new data here should ideally be done in the insta core controller
				 or in the core controller of your fork which is used for all modes.

		Arguments:
			pData - the struct that can store the values across map changes (write to this)
	*/
	virtual void OnDataPersist(CGameContext::CPersistentData *pData) {}

	/*
		Function: OnDataRestore
			Counter part to OnDataPersist()

			WARNING: see the warning section in OnDataPersist()
				 if you override this method and extend it in one gamemode
				 there will be data corruption on gametype change

		Arguments:
			pData - the struct that can store the values across map changes (read from here)
	*/
	virtual void OnDataRestore(const CGameContext::CPersistentData *pData) {}

	/*
		Function: OnRoundStart
			Will be called after OnInit when the server first launches
			Will also be called on the beginning of every round

			Beginning of a round is defined as after the warmup but before the countdown.

			For example if "sv_countdown_round_start" is set to "10"
			and someone runs the bang command "!restart 5" in chat
			this will happen:
				- 5 seconds warmup everyone can move around and warmup
				- OnRoundStart() is called
				- 10 seconds world is paused and there is a final countdown
				- all tees will be respawned and the game starts
	*/
	virtual void OnRoundStart() {}

	/*
		Function: OnRoundEnd
			Will be called at the beginning of the end of every round.
			If you need to run code after the waiting time in the death screen
			consider using `OnRoundStart()`
	*/
	virtual void OnRoundEnd() {}

	/*
		Function: OnGameTypeChange
			Called when the gamemode changes. Specifically if the controllers
			m_pGameType string changes. This can be used for gamemode cleanup
			that should only happen on switching to a different mode
			and not on `reload`, map change or round end.

		Arguments:
			pOldGameType - m_pGameType string of the old controller
			pNewGameType - m_pGameType string of the new controller
	*/
	virtual void OnGameTypeChange(const char *pOldGameType, const char *pNewGameType) {}

	/*
		Function: OnLaserHit
			Will be called before Character::TakeDamage() and CGameController::OnCharacterTakeDamage()

			this function was added in ddnet-insta and is a non standard controller method.
			neither ddnet nor teeworlds have this

		Arguments:
			Bounces - 1 and more is a wallshot
			From - client id of the player who shot the laser
			Weapon - probably either WEAPON_LASER or WEAPON_SHOTGUN
			pVictim - character that was hit

		Returns:
			true - to call TakeDamage
			false - to skip TakeDamage
	*/
	virtual bool OnLaserHit(int Bounces, int From, int Weapon, CCharacter *pVictim);

	/*
		Function: OnHammerHit
			Similar to CAntibot::OnHammerHit() called from the same spot.
			With same argument order with the additional argument Force which
			can inform you about the Force that would be applied on hit.
			You can also overwrite that value to change the hammer knockback.

			Unlike OnLaserHit() it is called from within CGameController::OnCharacterTakeDamage()

			Be careful the pPlayer that hit the hammer might not have a character anymore!
			`pPlayer->GetCharacter()` can be `nullptr` because tees can land a hammer in the tick
			they die.

		Arguments:
			pPlayer - The player that landed the hammer hit. Can be dead already. `pPlayer->GetCharacter()` can be `nullptr`.
				  If you still need information about the character that landed the hit.
				  Use `pPlayer->GetCharacterDeadOrAlive()` but be careful!
			pTarget - The player that got hit with the hammer
			Force - The force that will be applied to the hit character.
				It is already set to the default once this method is called.
				And you can overwrite the value if you want to apply
				a different velocity to the hit character.
	*/
	virtual void OnHammerHit(CPlayer *pPlayer, CPlayer *pTarget, vec2 &Force) {}

	/*
		Function: OnExplosionHits
			Will be called after every explosion.
			When all hit targets are known.
			At this point damage has already been dealt
			And players might have already been killed.
			All of that happens in CGameController::OnCharacterTakeDamage().

			Use this method if you need to know all targets of the explosion.

			Try to avoid dealing damage in this method otherwise it is duplicated
			with CGameController::OnCharacterTakeDamage().
			If you need to know all targets to deal damage you have to skip the damage dealing
			in CGameController::OnCharacterTakeDamage()
			Ideally by overwriting OnAppliedDamage()
			Do not use this method to deal damage that should happen in CGameController::OnCharacterTakeDamage().

		Arguments:
			OwnerId - Client Id of the player that triggered the explosion. Might be -1 if its not coming from a player but from the world.
			ExplosionHits - Characters that got hit by the explosion. They are not filtered yet by SkipDamage() you have to do that!
	*/
	virtual void OnExplosionHits(int OwnerId, CExplosionTarget *pTargets, int NumTargets) {}

	/*
		Function: OnFreeze
			Called when a player becomes frozen.
			By for example ddrace like freeze tiles or a fng laser
			or anticamper or anything really.

		Arguments:
			pPlayer - The player that got frozen
	*/
	virtual void OnFreeze(CPlayer *pPlayer) {}

	/*
		Function: OnUnfreeze
			Called when a player becomes unfrozen.
			See also OnFreeze

		Arguments:
			pPlayer - The player that got unfrozen
	*/
	virtual void OnUnfreeze(CPlayer *pPlayer) {}

	/*
		Function: ApplyFngHammerForce
			Hammers in fng have different tuning.
			If sv_fng_hammer is set the hammer is a bit stronger.
			This method applies this custom knock back.

		Arguments:
			pPlayer - The player that landed the hammer hit. Can be dead already. `pPlayer->GetCharacter()` can be `nullptr`.
				  If you still need information about the character that landed the hit.
				  Use `pPlayer->GetCharacterDeadOrAlive()` but be careful!
			pTarget - The player that got hit with the hammer
			Force - The force that will be applied to the hit character.
				It is already set to the default once this method is called.
				And you can overwrite the value if you want to apply
				a different velocity to the hit character.
	*/
	virtual void ApplyFngHammerForce(CPlayer *pPlayer, CPlayer *pTarget, vec2 &Force) {}

	/*
		Function: ApplyFngHammerForce
			Hammers in fng can unfreeze team mates.
			But not like in ddrace with one hit.
			It actually takes a few hits.
			And every hit decreases the freeze time a bit.
			This method is implementing this freeze time decrease.

		Arguments:
			pPlayer - The player that landed the hammer hit. Can be dead already. `pPlayer->GetCharacter()` can be `nullptr`.
				  If you still need information about the character that landed the hit.
				  Use `pPlayer->GetCharacterDeadOrAlive()` but be careful!
			pTarget - The player that got hit with the hammer
			Force - The force that will be applied to the hit character.
				It is already set to the default once this method is called.
				And you can overwrite the value if you want to apply
				a different velocity to the hit character.

				Actually not used in ddnet-insta
				can be used to implement your own freeze hammer that depends on how
				how far the hammer would throw for example
	*/
	virtual void FngUnmeltHammerHit(CPlayer *pPlayer, CPlayer *pTarget, vec2 &Force) {}

	/*
		Function: OnFireWeapon
			this function was added in ddnet-insta and is a non standard controller method.
			neither ddnet nor teeworlds have this

		Returns:
			return true to skip ddnet CCharacter::FireWeapon() behavior
			which is doing standard ddnet fire weapon things
	*/
	virtual bool OnFireWeapon(CCharacter &Character, int &Weapon, vec2 &Direction, vec2 &MouseTarget, vec2 &ProjStartPos) { return false; }

	/*
		Function: OnFireHook
			Called once when a players hook starts to fly.
			See also `OnHookAttachPlayer()` for when it hits another player.
	*/
	virtual void OnFireHook(class CCharacter *pCharacter) {}

	/*
		Function: OnMissedHook
			Called once for every hook that grabbed nothing.
	*/
	virtual void OnMissedHook(class CCharacter *pCharacter) {}

	/*
		Function: AmmoRegen
			Called directly after FireWeapon().
			Implements the vanilla weapon ammo reloading for the gun in ctf gametypes.
			And also handles the ammo regeneration for grenades in instagib modes such as
			gdm, gctf and zCatch if ammo limits are configured for these modes

		Arguments:
			pChr - Character that might gain new ammo
	*/
	virtual void AmmoRegen(CCharacter *pChr);

	/*
		Function: OnClientPacket
			hooks early into CServer::ProcessClientPacket
			similar to CGameContext::OnMessage but converts both system and game messages
			and it can also drop the message before the server processes it

		Returns:
			return true to consume the message and drop it before it gets passed to the server code
			return false to let regular server code process the message
	*/
	virtual bool OnClientPacket(int ClientId, bool Sys, int MsgId, struct CNetChunk *pPacket, class CUnpacker *pUnpacker) { return false; }

	/*
		Function: OnChatMessage
			hooks into CGameContext::OnSayNetMessage()
			after unicode check and teehistorian already happened

		Returns:
			return true to not run the rest of CGameContext::OnSayNetMessage()
			which would print it to the chat or run it as a ddrace chat command
	*/
	virtual bool OnChatMessage(const CNetMsg_Cl_Say *pMsg, int Length, int &Team, CPlayer *pPlayer) { return false; }

	/*
		Function: OnTeamChatCmd
			Called when a player runs the /team ddnet chat command
			Called before the ddnet code runs

		Returns:
			return true to not run the ddnet code
	*/
	virtual bool OnTeamChatCmd(IConsole::IResult *pResult) { return false; }

	/*
		Function: OnPauseChatCmd
			Called when a player runs the /pause ddnet chat command
			Contains the full implementation
	*/
	virtual void OnPauseChatCmd(IConsole::IResult *pResult, void *pUserData);

	/*
		Function: OnSpecChatCmd
			Called when a player runs the /spec ddnet chat command
			Contains the full implementation
	*/
	virtual void OnSpecChatCmd(IConsole::IResult *pResult, void *pUserData);

	/*
		Function: OnKillChatCmd
			Called when a player runs the /kill ddnet chat command
			Contains the full implementation

		Arguments:
			pResult - the parsed arguments passed to the chat command by the user
			pUserData - the callback context you can safely ignore. This is only useful
				    if you want to call the original static ddnet callback
	*/
	virtual void OnKillChatCmd(IConsole::IResult *pResult, void *pUserData);

	/*
		Function: OnInfoChatCmd
			Called when a player runs the /info ddnet chat command
			Contains the full implementation
	*/
	virtual void OnInfoChatCmd(IConsole::IResult *pResult, void *pUserData);

	/*
		Function: OnCreditsChatCmd
			Called when a player runs the /credits ddnet chat command
			Contains the full implementation
	*/
	virtual void OnCreditsChatCmd(IConsole::IResult *pResult, void *pUserData);

	/*
		Function: OnSetDDRaceTeam
			Called every time a player changes team
			Either by explicitly using the /teams command successfully
			or implicitly by dying or similar

		Returns:
			return true to not run the ddnet code
	*/
	virtual bool OnSetDDRaceTeam(int ClientId, int Team) { return false; }

	/*
		Function: OnRaceFinish
			Called when a player finishes the race (from ddnet).
			By touching the finish line.

		Arguments:
			pPlayer - the player that just finished
			TimeTicks - how many ticks the race took from start to end
				    to get the time in seconds you can do this
				    float Time = TimeTicks / (float)Server()->TickSpeed();
			pTimestamp - string of at which date exactly the finish happened

		Returns:
			return true to not run the ddnet code and drop the finish event
	*/
	virtual bool OnRaceFinish(class CPlayer *pPlayer, int TimeTicks, const char *pTimestamp) { return false; }

	/*
		Function: OnRaceStart
			Called when a player hit the start tile
			after ddnets start validation.

		Arguments:
			ClientId - id that started the race

		Returns:
			return true to not run the ddnet code and abort the start
	*/
	virtual bool OnRaceStart(int ClientId);

	/*
		Function: OnChangeInfoNetMessage
			hooks into CGameContext::OnChangeInfoNetMessage()
			after spam protection check

		Returns:
			return true to not run the rest of CGameContext::OnChangeInfoNetMessage()
	*/
	virtual bool OnChangeInfoNetMessage(const CNetMsg_Cl_ChangeInfo *pMsg, int ClientId) { return false; }

	/*
		Function: OnSkinChange7
			gets run if a 0.7 client requested a skin change
			after spam protection check

		Returns:
			return true to skip the default behavior and consume the event
	*/
	virtual bool OnSkinChange7(protocol7::CNetMsg_Cl_SkinChange *pMsg, int ClientId) { return false; }

	/*
		Function: OnSetTeamNetMessage
			hooks into CGameContext::OnSetTeamNetMessage()
			before any spam protection check

			See also CanJoinTeam() which is called after the validation

		Returns:
			return true to not run the rest of CGameContext::OnSetTeamNetMessage()
	*/
	virtual bool OnSetTeamNetMessage(const CNetMsg_Cl_SetTeam *pMsg, int ClientId);

	/*
		Function: OnKillNetMessage
			hooks into CGameContext::OnKillNetMessage()
			before any spam protection check.

			See also `OnSelfkill()` which only will be called on successful selfkill.

		Returns:
			return true to not run the rest of CGameContext::OnKillNetMessage()
	*/
	virtual bool OnKillNetMessage(int ClientId) { return false; }

	/*
		Function: DoSomethingElseInsteadOfSelfkill
			Called for every kill message the client sends
			Called before any checks such as kill protection
			Also called when `CanSelfkill()` returns false.
			This is just about abusing the kill bind for other actions.
			You can place your custom behavior here and return true
			to not actually self kill in that case.

		Arguments:
			pPlayer - the player that send the kill message
	*/
	virtual bool DoSomethingElseInsteadOfSelfkill(CPlayer *pPlayer) { return false; }

	/*
		Function: OnCallVoteNetMessage
			hooks into CGameContext::OnCallVoteNetMessage()
			before any spam protection check

			This is being called when a player creates a new vote

			See also `OnVoteNetMessage()`

		Returns:
			return true to not run the rest of CGameContext::OnCallVoteNetMessage()
	*/
	virtual bool OnCallVoteNetMessage(const CNetMsg_Cl_CallVote *pMsg, int ClientId)
	{
		return false;
	}

	/*
		Function: OnVoteNetMessage
			hooks into CGameContext::OnVoteNetMessage()
			before any spam protection check

			This is being called when a player votes yes or no.

			See also `OnCallVoteNetMessage()`

		Returns:
			return true to not run the rest of CGameContext::OnVoteNetMessage()
	*/
	virtual bool OnVoteNetMessage(const CNetMsg_Cl_Vote *pMsg, int ClientId) { return false; }

	/*
		Function: SendClientInfo7
			Called every time the server sends a 0.7
			Sv_ClientInfo net message.
			You can overwrite this to read the values being sent
			and also alter them.
			And also abort the send by not calling Server()->SendPackMsg()

		Arguments:
			pClientInfo - the client info that was filled by the ddnet-server that it would like to send
			RealClientId - The real client id of the player who's info we send
					    inside of pClientInfo there might be a fake translation id
			ClientId - Client that receives this net message
			Flags - the msg send flags like MSGFLAG_VITAL

		Returns:
			return true when the message was actually sent
	*/
	virtual bool SendClientInfo7(
		const protocol7::CNetMsg_Sv_ClientInfo *pClientInfo,
		int RealClientId,
		int ClientId,
		int Flags);

	/*
		Function: SendClientDrop7
			Called every time the server sends a 0.7
			Sv_ClientDrop net message.
			You can overwrite this to read the values being sent
			and also alter them.
			And also abort the send by not calling Server()->SendPackMsg()

		Arguments:
			pMsg - the info that was filled by the ddnet-server that it would like to send
			RealClientId - The real client id of the player who's disconnect we send
				       inside of pMsg there might be a fake translation id
			ClientId - Client that receives this net message
			Flags - the msg send flags like MSGFLAG_VITAL

		Returns:
			return true when the message was actually sent
	*/
	virtual bool SendClientDrop7(
		const protocol7::CNetMsg_Sv_ClientDrop *pMsg,
		std::optional<int> RealClientId,
		int ClientId,
		int Flags);

	/*
		Function: GetPlayerTeam
			wraps CPlayer::GetTeam()
			to spoof fake teams for different versions
			this can be used to place players into spec for 0.6 and dead spec for 0.7

		Arguments:
			pPlayer - The player who we ask for the team
			Sixup - will be true if that team value is sent to a 0.7 connection and false otherwise

		Returns:
			as integer TEAM_RED, TEAM_BLUE or TEAM_SPECTATORS
	*/
	virtual int GetPlayerTeam(class CPlayer *pPlayer, bool Sixup);

	/*
		Function: HasVanillaShotgun
			Check if a given player currently has a vanilla
			or ddrace shotgun.
			Where vanilla shotgun is defined as a shotgun that
			shoots multiple bullets which damage on hit.
			And a ddrace shotgun is a shotgun that shoots a single laser which pulls on hit.

			Even instagib shotguns where every bullet kills instantly
			are considered vanilla shotguns in this case.

		Arguments:
			pPlayer - player that will be checked

		Returns:
			true - if that pPlayer currently has a vanilla shotgun equipped
			false - if that pPlayer has a ddrace shotgun
	*/
	virtual bool HasVanillaShotgun(class CPlayer *pPlayer) { return m_IsVanillaGameType; }

	/*
		Function: GetDefaultWeapon
			Returns the weapon the tee should spawn with.
			Is not a complete list of all weapons the tee gets on spawn.

			The complete list of weapons depends on the active controller and what it sets in
			its OnCharacterSpawn() if it is a gamemode without fixed weapons
			it depends on sv_spawn_weapons then it will call IGameController:SetSpawnWeapons()
	*/
	virtual int GetDefaultWeapon(class CPlayer *pPlayer) { return WEAPON_GUN; }

	/*
		Function: SetSpawnWeapons
			Is empty by default because ddnet and many ddnet-insta modes cover that in
			IGameController::OnCharacterSpawn()
			This method was added to set spawn weapons independently of the gamecontroller
			so we can use the same zCatch controller for laser and grenade zCatch

			It is also different from GetDefaultWeapon() because it could set more then one weapon.

			All gamemodes that allow different type of spawn weapons should call SetSpawnWeapons()
			in their OnCharacterSpawn() hook and also set the default weapon to GetDefaultWeaponBasedOnSpawnWeapons()
	*/
	virtual void SetSpawnWeapons(class CCharacter *pChr) {}

	/*
		Function: UpdateSpawnWeapons
			called when the config sv_spawn_weapons is updated
			to update the internal enum

		Arguments:
			Silent - if false it might print warnings to the admin console
			Apply - if false it has no effect. Used to make sure spawn weapons only get changed on reload.
	*/
	virtual void UpdateSpawnWeapons(bool Silent = false, bool Apply = false) {}

	/*
		Function: IsWinner
			called on disconnect and round end
			used to track stats

		Arguments:
			pPlayer - the player to check
			pMessage - should be sent to pPlayer in chat contains messages such as "you gained one win", "this win did not count because xyz"
			SizeOfMessage - size of the message buffer
	*/
	virtual bool IsWinner(const CPlayer *pPlayer, char *pMessage, int SizeOfMessage) { return false; }

	/*
		Function: IsLoser
			called on disconnect and round end
			used to track stats

		Arguments:
			pPlayer - the player to check
	*/
	virtual bool IsLoser(const CPlayer *pPlayer) { return false; }

	/*
		Function: WinPointsForWin
			Computes the amount of win points for winning a round.
			"win points" are points you can only get by winning.
			The purpose of differentiating between amount of wins and
			win points is to have some kind of value of the win.
			Some wins are harder to obtain than others depending on
			the amount of enemies and scorelimit for example.

			By default the reward will be amount of enemies plus score on round end.
			In zCatch it only depends on the amount of kills in the winning streak.
			These are WinPoints are not to be confused with regular round Points.

		Arguments:
			pPlayer - the player that won
	*/
	virtual int WinPointsForWin(const CPlayer *pPlayer);

	/*
		Function: IsPlaying
			Should return true if the player is playing. But the player does not have to
			be alive. And might be currently in team spectators (for example LMS/zCatch).

			Should return false if the player is intentionally spectating
			and not participating in the game at all.

			This replaces the pPlayer->m_Team == TEAM_SPECTATORS check because it supports
			also dead players and any other situations where players that are technically not
			just watching the game end up in the spectator team for a short period of time.

		Arguments:
			pPlayer - the player to check
	*/
	virtual bool IsPlaying(const CPlayer *pPlayer);

	/*
		Function: CreateAccountsTable
			This is implemented in accounts.cpp you should not have to override it.
			It will be called on server start or when accounts are turned on during
			runtime of the server.
			It does create the main accounts table and also additional tables
			that were activated by the current game mode.
	*/
	virtual void CreateAccountsTable() {}

	/*
		Function: OnLogin
			Called when the login thread finished successfully
			and a player entered a correct username password combination
			using the /login chat command

		Arguments:
			pAccount - the account data that was loaded
			pPlayer - player that logged in
	*/
	virtual void OnLogin(const CAccount *pAccount, class CPlayer *pPlayer) {}

	/*
		Function: OnRegister
			Called when the register thread finished successfully
			this is triggered by a player using the /register chat command

		Arguments:
			pPlayer - player that logged in
	*/
	virtual void OnRegister(class CPlayer *pPlayer) {}

	/*
		Function: LogoutAccount
			Called when a player uses the logout chat command
			or leaves the game.
			Makes sure the account is correctly logged out.

			You can override this method to run additional code on logout
			but make sure to call the parents method otherwise the accounts
			get locked on disconnect.

		Arguments:
			pPlayer - player that logged out or disconnected
			pSuccessMessage - string that will be printed to the logged in player in chat after successful logout
			IsDisconnect - if the logout was triggered by disconnect
	*/
	virtual void LogoutAccount(class CPlayer *pPlayer, const char *pSuccessMessage, bool IsDisconnect) {}

	/*
		Function: LogoutAllAccounts
			Logs out all players on this server.
			This is implemented in the insta core controller.

		Arguments:
			pSuccessMessage - string that will be printed to the logged out player in chat after successful logout
	*/
	virtual void LogoutAllAccounts(const char *pSuccessMessage = "Logged out of account") {}

	/*
		Function: OnLogout
			Called on successful logout.
			This is not guaranteed to be called!
			If a player disconnects this will not be called.
			It is only used for the logout chat command.

			If you need to run code on every logout.
			Hook into the login start which is `LogoutAccount()`

		Arguments:
			pPlayer - player that logged out
	*/
	virtual void OnLogout(class CPlayer *pPlayer, const char *pMessage) {}

	/*
		Function: IsAccountRatelimited
			If the user is ratelimited and can not run any account database actions.
			This block chat commands such as /login, /logout, /register, /changepassword
			if it returns true.

			Can later also be extended to implement anti bruteforce protection.

		Arguments:
			ClientId - id of the player to check, can be -1 for econ
			pReason - buffer the reason for ratelimit will be written to (can be null) will be an empty string if not ratelimited
			ReasonSize - size of the pReason in bytes

		Returns:
			true - if all account operations (except saving on disconnect) should be blocked
			false - if all account operations are allowed
	*/
	virtual bool IsAccountRatelimited(int ClientId, char *pReason, int ReasonSize) { return false; }

	/*
		Function: IsAccountRconCmdRatelimited
			If the user is ratelimited and can not run any account related rcon
			commands that operate on the database.

			This blocks rcon commands such as "acc_set_password"
			if it returns true.

		Arguments:
			ClientId - id of the player to check
			pReason - buffer the reason for ratelimit will be written to (can be null) will be an empty string if not ratelimited
			ReasonSize - size of the pReason in bytes

		Returns:
			true - if all rcon account operations (not affecting own account only rcon commands)
			false - if all rcon account operations are allowed
	*/
	virtual bool IsAccountRconCmdRatelimited(int ClientId, char *pReason, int ReasonSize) { return false; }

	/*
		Function: RconAccountList
			Called when an admin uses the "acc_list" rcon command.

		Arguments:
			pSearch - string to search for and filter the list (should show all entries when empty)
	*/
	virtual void RconAccountList(const char *pSearch) {}

	/*
		Function: RconForceSetPassword
			Called when an admin uses the "acc_set_password" rcon command.
			This method initiates the process.

		Arguments:
			ClientId - Client Id of the admin that initiated the request
				   can be -1 for econ and fifo
			pUsername - account that should be updated
			pPassword - new password that will overwrite the old one
	*/
	virtual void RconForceSetPassword(int ClientId, const char *pUsername, const char *pPassword) {}

	/*
		Function: RconForceLogout
			Called when an admin uses the "acc_logout" rcon command.
			This method initiates the process.

		Arguments:
			ClientId - Client Id of the admin that initiated the request
				   can be -1 for econ and fifo
			pUsername - account that should be logged out
	*/
	virtual void RconForceLogout(int ClientId, const char *pUsername) {}

	/*
		Function: RconLockAccount
			Called when an admin uses the "acc_lock" rcon command.
			This method initiates the process.

		Arguments:
			ClientId - Client Id of the admin that initiated the request
				   can be -1 for econ and fifo
			pUsername - account that should be locked
	*/
	virtual void RconLockAccount(int ClientId, const char *pUsername) {}

	/*
		Function: RconUnlockAccount
			Called when an admin uses the "acc_unlock" rcon command.
			This method initiates the process.

		Arguments:
			ClientId - Client Id of the admin that initiated the request
				   can be -1 for econ and fifo
			pUsername - account that should be unlocked
	*/
	virtual void RconUnlockAccount(int ClientId, const char *pUsername) {}

	/*
		Function: RconAccountInfo
			Called when an admin uses the "acc_info" rcon command.
			This method initiates the process.

		Arguments:
			ClientId - Client Id of the admin that initiated the request
				   can be -1 for econ and fifo
			pUsername - account that should be displayed
	*/
	virtual void RconAccountInfo(int ClientId, const char *pUsername) {}

	/*
		Function: RconAccountStatus
			Called when an admin uses the "acc_status" rcon command.
			This method initiates the process.

		Arguments:
			ClientId - Client Id of the admin that initiated the request
				   can be -1 for econ and fifo
	*/
	virtual void RconAccountStatus(int ClientId) {}

	/*
		Function: RconAccountRatelimits
			Called when an admin uses the "acc_ratelimits" rcon command.
			This method initiates the process.

		Arguments:
			AdminClientId - Client Id of the admin that initiated the request
					can be -1 for econ and fifo
			VictimClientId - Client Id of the player whose ratelimits are being checked or reset
			pCommand - this is the argument passed by the admin. We expect this to be "reset" or empty.
	*/
	virtual void RconAccountRatelimits(int AdminClientId, int VictimClientId, const char *pCommand) {}

	/*
		Function: RequestChangePassword
			Called when a player uses the changepassword chat command.
			See also `OnChangePassword()` which is called when the password change
			was applied successfully.

			You can override this method to run additional code on password change
			but make sure to call the parents method.

		Arguments:
			pPlayer - player that requested a password change
	*/
	virtual void RequestChangePassword(class CPlayer *pPlayer, const char *pOldPassword, const char *pNewPassword) {}

	/*
		Function: OnChangedPassword
			Called on successful password change.
			This is not guaranteed to be called!
			If a player disconnects this will not be called.
			It is only used for the changepassword chat command.

			If you need to run code on every password change attempt.
			Hook into the request start which is `RequestChangePassword()`

		Arguments:
			pPlayer - player that changed the password
	*/
	virtual void OnChangePassword(class CPlayer *pPlayer) {}

	/*
		Function: OnFailedAccountLogin
			Called if a /login chat command failed

		Arguments:
			pPlayer - player that requested the login
			pErrorMsg - the error message that will be sent to the user in the chat
			pUsername - the username of the account that the player tried to log in to
	*/
	virtual void OnFailedAccountLogin(class CPlayer *pPlayer, const char *pErrorMsg, const char *pUsername) {}

	/*
		Function: ChatCmdDisplayName
			Called when a player uses the /displayname chat command.

			You can override this method to run additional code on name claim attempt
			but make sure to call the parents method.

		Arguments:
			pPlayer - player that requested a name claim
	*/
	virtual void ChatCmdDisplayName(class CPlayer *pPlayer) {}

	/*
		Function: ChatCmdLockName
			Called when a player uses the /lockname chat command.

			You can override this method to run additional code on name protect attempt
			but make sure to call the parents method.

		Arguments:
			pPlayer - player that requested a name claim
	*/
	virtual void ChatCmdLockName(class CPlayer *pPlayer) {}

	/*
		Function: OnDisplayNameSet
			Called when the display name was successfully set
			and the pPlayers account is now the name owner.
			This happens when someone uses the /displayname chat command

		Arguments:
			pPlayer - player that requested a name claim
			pDisplayName - the display name that was claimed
			pUsername - username of the account that now owns the name
	*/
	virtual void OnDisplayNameSet(class CPlayer *pPlayer, const char *pDisplayName, const char *pUsername) {}

	/*
		Function: OnNameLocked
			Called when the /lockname worker thread finished
			prints the success message to the user

		Arguments:
			pPlayer - player that requested a name claim
			pDisplayName - the display name that was claimed
			pUsername - username of the account that now owns the name
			IsProtected - the new locked state because the command toggles the lock on and off
	*/
	virtual void OnNameLocked(class CPlayer *pPlayer, const char *pDisplayName, const char *pUsername, bool IsProtected) {}

	/*
		Function: OnShowStatsAll
			called from the main thread when a SQL worker finished querying stats from the database

		Arguments:
			pStats - stats struct to display
			pRequestingPlayer - player who initiated the stats request (might differ from the requested player)
			pRequestedName - player name the stats belong to
	*/
	virtual void OnShowStatsAll(const CSqlStatsPlayer *pStats, class CPlayer *pRequestingPlayer, const char *pRequestedName) {}

	/*
		Function: OnShowRoundStats
			called when /stats command is executed
			print your gamemode specific round stats here

		Arguments:
			pStats - stats struct to display
			pRequestingPlayer - player who initiated the stats request (might differ from the requested player)
			pRequestedName - player name the stats belong to
	*/
	virtual void OnShowRoundStats(const CSqlStatsPlayer *pStats, class CPlayer *pRequestingPlayer, const char *pRequestedName) {}

	/*
		Function: OnShowMultis
			called from the main thread when a SQL worker finished querying stats from the database
			called when someone uses the /multis chat command

		Arguments:
			pStats - stats struct to display
			pRequestingPlayer - player who initiated the stats request (might differ from the requested player)
			pRequestedName - player name the stats belong to
	*/
	virtual void OnShowMultis(const CSqlStatsPlayer *pStats, class CPlayer *pRequestingPlayer, const char *pRequestedName) {}

	/*
		Function: OnShowSteals
			called from the main thread when a SQL worker finished querying stats from the database
			called when someone uses the /steals chat command

		Arguments:
			pStats - stats struct to display
			pRequestingPlayer - player who initiated the stats request (might differ from the requested player)
			pRequestedName - player name the stats belong to
	*/
	virtual void OnShowSteals(const CSqlStatsPlayer *pStats, class CPlayer *pRequestingPlayer, const char *pRequestedName) {}

	/*
		Function: OnLoadedNameStats
			Called when the stats request finished that fetches the
			stats for players that just connected or changed their name

			This can be used for save servers to display the players
			all time stats in the scoreboard

			It is called when the sql worker finished no matter if previous stats
			were found or not. If no stats were found for this name yet the stats
			will be a nullptr.

		Arguments:
			pStatsOrNullptr - stats struct that was loaded or nullptr if the player did not collect
					  any stats on this name yet
			pName - the name that was looked up. This should in most cases match the pPlayer's current
				in game name but is not guaranteed to be the same. The names can differe if the
				user performed a rename while the worker thread was running.
			pPlayer - player the stats are from
	*/
	virtual void OnLoadedNameStats(const CSqlStatsPlayer *pStatsOrNullptr, const char *pName, class CPlayer *pPlayer) {}

	/*
		Function: OnShowRank
			called from the main thread when a SQL worker finished querying a rank from the database

		Arguments:
			Rank - is the rank the player got with its score compared to all other players (lower is better)
			RankedScore - is the score that was used to obtain the rank if its ranking kills this will be the amount of kills
			pRankType - is the displayable string that shows the type of ranks (for example "Kills")
			pRequestingPlayer - player who initiated the stats request (might differ from the requested player)
			pRequestedName - player name the stats belong to
	*/
	virtual void OnShowRank(
		int Rank,
		int RankedScore,
		const char *pRankType,
		class CPlayer *pRequestingPlayer,
		const char *pRequestedName) {}

	/*
		Function: IsStatTrack
			Called before stats changed.
			If this returns false the stats will not be updated.
			This is used to protect against farming. Define for example a minimum amount of in game players
			required to count the stats.

		Arguments:
			pReason - reason buffer for stat track being off
			SizeOfReason - reason buffer size

		Returns:
			true - count stats
			false - do not count stats
	*/
	virtual bool IsStatTrack(char *pReason = nullptr, int SizeOfReason = 0)
	{
		if(pReason)
			pReason[0] = '\0';
		return true;
	}

	/*
		Function: SaveStatsOnRoundEnd
			Called for every player on round end once
			the base_pvp controller implements stats saving
			you probably do not need to extend this.
			If a player leaves before round end the method
			SaveStatsOnDisconnect() will be called.

		Arguments:
			pPlayer - player to save stats for
	*/
	virtual void SaveStatsOnRoundEnd(CPlayer *pPlayer) {}

	/*
		Function: SaveStatsOnDisconnect
			Called for every player that leaves the game
			unless the game state is in round end
			then SaveStatsOnRoundEnd() was already called

		Arguments:
			pPlayer - player to save stats for
	*/
	virtual void SaveStatsOnDisconnect(CPlayer *pPlayer) {}
	/*
		Function: LoadNewPlayerNameData
			Similar to ddnets LoadPlayerData()
			Called on player connect and name change
			used to load stats for that name

		Arguments:
			pPlayer - player to load the stats for
	*/
	virtual void LoadNewPlayerNameData(class CPlayer *pPlayer) {}
	virtual void OnPlayerReadyChange(class CPlayer *pPlayer); // 0.7 ready change
	virtual int SnapGameInfoExFlags(int SnappingClient, int DDRaceFlags) { return DDRaceFlags; }
	virtual int SnapGameInfoExFlags2(int SnappingClient, int DDRaceFlags) { return DDRaceFlags; }

	/*
		Function: SnapPlayerFlags7
			Set custom player flags for 0.7 connections.

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot
			pPlayer - CPlayer that is being snapped
			PlayerFlags7 - the flags that were already set for that player by ddnet

		Returns:
			return the new flags value that should be snapped to the SnappingClient
	*/
	virtual int SnapPlayerFlags7(int SnappingClient, CPlayer *pPlayer, int PlayerFlags7) { return PlayerFlags7; }

	/*
		Function: SnapClientInfo
			Alter snap info on send

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot
			pPlayer - CPlayer that is being snapped
			pClientInfo - (in and output) info that is being snappend which is already pre filled by ddnet and can be altered.
	*/
	virtual void SnapClientInfo(int SnappingClient, CPlayer *pPlayer, CNetObj_ClientInfo *pClientInfo) {}

	/*
		Function: SnapPlayerInfo6
			Alter snap values for 0.6 snapshots.
			For 0.7 use `SnapPlayerFlags7()` and `SnapPlayerScore()`

			Be careful with setting `pPlayerInfo->m_Score` to not overwrite
			what `SnapPlayerScore()` tries to set.

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot
			pPlayer - CPlayer that is being snapped
			pPlayerInfo - (in and output) info that is being snappend which is already pre filled by ddnet and can be altered.
	*/
	virtual void SnapPlayerInfo6(int SnappingClient, CPlayer *pPlayer, CNetObj_PlayerInfo *pPlayerInfo) {}

	/*
		Function: SnapFlagCarrierRed
			This value is fetched and snapped by the insta core controller
			if the gameflag teams or gameflag flags is set
			that is `IGameController::m_GameFlags`
			being set to `GAMEFLAG_FLAGS` or `GAMEFLAG_TEAMS`

			See also `SnapFlagCarrierBlue`

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot

		Returns:
			return the flag holders client id value that will be included in the snapshot
	*/
	virtual int SnapFlagCarrierRed(int SnappingClient) { return 0; }

	/*
		Function: SnapFlagCarrierBlue
			This value is fetched and snapped by the insta core controller
			if the gameflag teams or gameflag flags is set
			that is `IGameController::m_GameFlags`
			being set to `GAMEFLAG_FLAGS` or `GAMEFLAG_TEAMS`

			See also `SnapFlagCarrierRed`

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot

		Returns:
			return the flag holders client id value that will be included in the snapshot
	*/
	virtual int SnapFlagCarrierBlue(int SnappingClient) { return 0; }

	/*
		Function: SnapTeamscoreRed
			This value is fetched and snapped by the insta core controller
			if the gameflag teams or gameflag flags is set
			that is `IGameController::m_GameFlags`
			being set to `GAMEFLAG_FLAGS` or `GAMEFLAG_TEAMS`

			See also `SnapTeamscoreBlue`

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot

		Returns:
			return the score value that will be included in the snapshot and shown in the scoreboard
	*/
	virtual int SnapTeamscoreRed(int SnappingClient) { return 0; }

	/*
		Function: SnapTeamscoreBlue
			This value is fetched and snapped by the insta core controller
			if the gameflag teams or gameflag flags is set
			that is `IGameController::m_GameFlags`
			being set to `GAMEFLAG_FLAGS` or `GAMEFLAG_TEAMS`

			See also `SnapTeamscoreRed`

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot

		Returns:
			return the score value that will be included in the snapshot and shown in the scoreboard
	*/
	virtual int SnapTeamscoreBlue(int SnappingClient) { return 0; }
	virtual void SnapDDNetCharacter(int SnappingClient, CCharacter *pChr, CNetObj_DDNetCharacter *pDDNetCharacter) {}
	virtual void SnapDDNetPlayer(int SnappingClient, CPlayer *pPlayer, CNetObj_DDNetPlayer *pDDNetPlayer) {}
	virtual int SnapRoundStartTick(int SnappingClient);
	virtual int SnapTimeLimit(int SnappingClient);
	virtual void SnapGameInfoEx(int SnappingClient, CNetObj_GameInfoEx *pGameInfoEx) {}

	/*
		Function: SnapGameData7
			Alter snap values for 0.7 snapshots.

		Arguments:
			SnappingClient - Client Id of the player that will receive the snapshot
			pGameData - (in and output) info that is being snappend which is already pre filled by ddnet and can be altered.
	*/
	virtual void SnapGameData7(int SnappingClient, protocol7::CNetObj_GameData *pGameData) {}

	/*
		Function: GetCarriedFlag
			Returns the type of flag the given player is currently carrying.
			Flag refers here to a CTF gametype flag which is either red, blue or none.

		Arguments:
			pPlayer - player to check

		Returns:
			FLAG_NONE -1
			FLAG_RED  0
			FLAG_BLUE 2
	*/
	virtual int GetCarriedFlag(class CPlayer *pPlayer);

	/*
		Function: InitPlayer
			Called once for every new CPlayer object that is being constructed
			is only called when a new player connects
			not on round end.
			See also `RoundInitPlayer()`

		Arguments:
			pPlayer - newly joined player
	*/
	virtual void InitPlayer(class CPlayer *pPlayer) {}

	/*
		Function: ResetPlayerScore
			Called for every player on join and round start.
			By default this sets the player score to 0.
			You can overwrite this if you start with a different score
			or use different kind of scores such as time score.

		Arguments:
			pPlayer - the player whose score will be reset
	*/
	virtual void ResetPlayerScore(class CPlayer *pPlayer);

	/*
		Function: ServerInfoScoreKind
			The ddnet master server supports two types of scores.
			There is timescore and points score.
			This method determines which of these types should be used
			for the server browser. This will not be visible in game.
			For in game scoreboard score type see the method
			`PlayerScoreKind()`
	*/
	virtual EScoreKind ServerInfoScoreKind() { return EScoreKind::TIME; }

	/*
		Function: PlayerScoreKind
			The scoreboard can show either points or times.
			Each player can have a different type of score.
			The actual score value that will end up in the scoreboard
			is determined by `SnapPlayerScore()`

			The type of score that will be displayed in the
			master server is different for that see `ServerInfoScoreKind()`.

		Arguments:
			pPlayer - the player that will see the score kind in his scoreboard
	*/
	virtual EScoreKind PlayerScoreKind(class CPlayer *pPlayer) { return EScoreKind::TIME; }

	/*
		Function: RoundInitPlayer
			Called for all players when a new round starts
			And also for all players that join
			See also `InitPlayer()`

		Arguments:
			pPlayer - player that was connected on round start
	*/
	virtual void RoundInitPlayer(class CPlayer *pPlayer) {}

	virtual bool CanSelfkillWhileFrozen(class CPlayer *pPlayer) { return true; }
	virtual bool CanUserJoinTeamWhileFrozen(class CPlayer *pPlayer, int Team) { return CanSelfkillWhileFrozen(pPlayer); }

	/*
		Function: CanUserJoinTeam
			This is called when a client tries to initiate a team change.
			There is also `CanJoinTeam()` which is called on join and checks slot limits.
			The `CanUserJoinTeam()` only gets called when the user explicitly tries to change the team.

		Arguments:
			pPlayer - the player that attempted a manual team change
			Team - TEAM_RED, TEAM_BLUE or TEAM_SPECTATORS
			pErrorReason - the buffer the error will be written to, only happens on return false
				       but it can also be empty if it should silently block it
			ErrorReasonSize - the size of the error buffer in bytes

		Returns:
			EAllowed::YES - if the user can join this team right now
			EAllowed::NO - if the user can not join this team
			EAllowed::LATER - if the user can not join the team right now but possibly later
					  in that case we queue an automated team change for when it is possible
	*/
	virtual EAllowed CanUserJoinTeam(class CPlayer *pPlayer, int Team, char *pErrorReason, int ErrorReasonSize) { return EAllowed::YES; }

	virtual bool CanSelfkill(class CPlayer *pPlayer, char *pErrorReason, int ErrorReasonSize) { return true; }

	/*
		Function: DoTeamBalance
			Makes sure players are evenly distributed
			across team red and blue.

			Only affects team based modes.

			Will be called automatically if the user set
			the config variable.
			Or if an admin used the force_teambalance rcon command
	*/
	virtual void DoTeamBalance();

	/*
		Function: CanBeMovedOnBalance
			Check if a player can be moved during balance

		Arguments:
			ClientId - id of the player that is a candidate for balance move

		Returns:
			true - allow to move this player to another team
			false - do not allow to move this player to another team
	*/
	virtual bool CanBeMovedOnBalance(int ClientId) { return true; }

	/*
		Function: BallReset
			Schedules the ball to reappear after a specified number of seconds for a given team.

		Arguments:
			DDrTeam - The team index for which the ball respawn is being scheduled.
			Seconds - The number of seconds until e ball will appear.
	*/
	virtual void BallReset(int DDrTeam, int Seconds) {}

	/*
		Function: CheckTeamBalance
			Called on tick to check if teams should be balanced.
			Will then call DoteamBalance() to do the actual balancing.

			TODO: should this really be virtual?
	*/
	virtual void CheckTeamBalance();

	/*
		Function: FreeInGameSlots
			The amount of free in game slots.
			Used to block players from joining the game if
			for example a 1vs1 one is running and already
			2 players are playing.

			In ddnet-insta this value is more complex than
			looking at read red + team blue and the SvPlayerSlots / SvSpectatorSlots config
			because we also have game modes such as zCatch
			where players can be spectators during the time they are dead
			but they are still considered active players
			while there are also permanent spectators that do not
			occupy any slots.

			Call this method if you want to know how many players can still join the game.
			And overwrite it if you have a more custom demand to count these than
			looking at players that are not spectators.

			If this method returns 0 players will see this error in the broadcast
			"Only %d active players are allowed"
	*/
	virtual int FreeInGameSlots();
	virtual CClientMask FreezeDamageIndicatorMask(CCharacter *pChr);

	// See also ddnet's SetArmorProgress() and ddnet-insta's SetArmorProgressEmpty()
	// used to keep armor progress bar in ddnet gametype
	// but remove it in favor of correct armor in vanilla based gametypes
	virtual void SetArmorProgressFull(CCharacter *pCharacter);

	// See also ddnet's SetArmorProgress() and ddnet-insta's SetArmorProgressFull()
	// used to keep armor progress bar in ddnet gametype
	// but remove it in favor of correct armor in vanilla based gametypes
	virtual void SetArmorProgressEmpty(CCharacter *pCharacter);

	// ddnet has grenade
	// but the actual implementation is in CGameControllerBasePvp::IsGrenadeGameType()
	virtual bool IsGrenadeGameType() const { return true; }
	virtual bool IsFngGameType() const { return false; }
	virtual bool IsTrainFngGameType() const { return false; }
	virtual bool IsZcatchGameType() const { return false; }
	bool IsVanillaGameType() const { return m_IsVanillaGameType; }

	// https://github.com/ddnet-insta/ddnet-insta/issues/364
	// returns true if sv_gametype is "ddnet"
	// in that case it should behave as close to unmodified ddnet as possible
	virtual bool IsPureDDNetGameType() const { return true; }

	// https://github.com/ddnet-insta/ddnet-insta/issues/364
	// returns true if sv_gametype is "ddnet" or "ddrace"
	virtual bool IsDDRaceGameType() const { return true; }

	virtual bool IsBlockGameType() const { return false; }
	virtual bool IsFootGameType() const { return false; }
	virtual bool IsBombGameType() const { return false; }
	virtual bool UnfreezeOnHammerHit() const { return true; }
	virtual bool UnfreezeOnLaserHit() const { return IsDDRaceGameType(); }

	// returning true here means the current mode moves dead players to
	// spectators. Modes that use this are for example zCatch and bomb.
	virtual bool IsDeadSpecGameType() { return false; }

	/*
		Function: YouWillJoinSpecMessage
			Override this in your dead spec mode
			to have a custom message instead of

			"You will join the spectators automatically once it is possible"
			provided by insta core

			this is called when a dead player clicks the
			join game button and will be moved to regular spectators
			as soon as he would respawn

		Arguments:
			pPlayer - player that attempted a team switch
			pMsg - buffer you can write a custom broadcast string to
			MsgLen - maximum length in bytes of the pMsg buffer
	*/
	virtual void YouWillJoinSpecMessage(CPlayer *pPlayer, char *pMsg, size_t MsgLen) {}

	/*
		Function: YouWillJoinGameMessage
			Override this in your dead spec mode
			to have a custom message instead of

			"You will join the game automatically once it is possible"
			provided by insta core

			this is called when a dead player clicks the
			join game button and will be moved to the game
			as soon as he would respawn

		Arguments:
			pPlayer - player that attempted a team switch
			pMsg - buffer you can write a custom broadcast string to
			MsgLen - maximum length in bytes of the pMsg buffer
	*/
	virtual void YouWillJoinGameMessage(CPlayer *pPlayer, char *pMsg, size_t MsgLen) {}

	/*
		Function: CanStillJoinDeadSpecGame
			Not to be confused with `CanJoinTeam()`
			this is a specialized method to check if spectators
			are still allowed to join the game.
			This should be only used to block joining a game too late
			where it would be a unfair advantage.
			This applies to dead spec modes such as zCatch and bomb.
			See also `IsDeadSpecGameType()`.
			This will only return false if the current round is already
			progressed so far that joining now would be unfair.
			It does not handle slot limits, dead state and other things.

		Arguments:
			pPlayerOrNullptr - player that attempted to join the game
					   WARNING: as the name suggests this is expected to be null
						    that happens when we pick a team for the player on join
						    before the player instance is created

			pMsg - buffer the error message will be written to if returned false
			MsgLen - maximum length in bytes of the pMsg buffer

		Returns:
			true - if the current round still allows joining make sure to also call `CanJoinTeam()` to be sure
			false - if the current round is progressed so far that players have to wait for the next round
	*/
	virtual bool CanStillJoinDeadSpecGame(const CPlayer *pPlayerOrNullptr, char *pMsg, size_t MsgLen) { return true; }

	// TODO: remove this or properly document what vanilla means
	bool m_IsVanillaGameType = false;
	// decides if own grenade explosions
	// or laser wallshots should harm the own tee
	// that includes vanilla damage, fng freeze and instagib kills
	bool m_SelfDamage = true;
	int m_DefaultWeapon = WEAPON_GUN;
	void CheckReadyStates(int WithoutId = -1);
	bool GetPlayersReadyState(int WithoutId = -1, int *pNumUnready = nullptr);
	void SetPlayersReadyState(bool ReadyState);
	bool IsPlayerReadyMode();
	void ToggleGamePause();
	void AbortWarmup()
	{
		if((m_GameState == IGS_WARMUP_GAME || m_GameState == IGS_WARMUP_USER) && m_GameStateTimer != TIMER_INFINITE)
		{
			SetGameState(IGS_GAME_RUNNING);
		}
	}
	void SwapTeamscore()
	{
		if(!IsTeamPlay())
			return;

		int Score = m_aTeamscore[TEAM_RED];
		m_aTeamscore[TEAM_RED] = m_aTeamscore[TEAM_BLUE];
		m_aTeamscore[TEAM_BLUE] = Score;
	}

	void AddTeamscore(int Team, int Score);

	// balancing
	enum
	{
		TBALANCE_CHECK = -2,
		TBALANCE_OK,
	};
	int m_aTeamSize[protocol7::NUM_TEAMS];
	// will be the first server tick where
	// teams started to be unbalanced
	// or the magic values TBALANCE_CHECK and TBALANCE_OK
	int m_UnbalancedTick = TBALANCE_OK;

	// game
	enum EGameState
	{
		// internal game states
		IGS_WARMUP_GAME, // warmup started by game because there're not enough players (infinite)
		IGS_WARMUP_USER, // warmup started by user action via rcon or new match (infinite or timer)

		IGS_START_COUNTDOWN_ROUND_START, // start countown to start match/round (tick timer)
		IGS_START_COUNTDOWN_UNPAUSE, // start countown to unpause the game

		IGS_GAME_PAUSED, // game paused (infinite or tick timer)
		IGS_GAME_RUNNING, // game running (infinite)

		IGS_END_ROUND, // round is over (tick timer)
	};
	EGameState m_GameState;
	EGameState GameState() const { return m_GameState; }
	bool IsWarmup() const { return m_GameState == IGS_WARMUP_GAME || m_GameState == IGS_WARMUP_USER; }
	bool IsInfiniteWarmup() const { return IsWarmup() && m_GameStateTimer == TIMER_INFINITE; }
	int IsGameRunning() const { return m_GameState == IGS_GAME_RUNNING; }
	int IsGameCountdown() const { return m_GameState == IGS_START_COUNTDOWN_ROUND_START || m_GameState == IGS_START_COUNTDOWN_UNPAUSE; }
	int m_GameStateTimer;

	enum EWinType
	{
		// First player or team to reach sv_scorelimit wins.
		WIN_BY_SCORE,

		// Last player or team to stay alive wins.
		WIN_BY_SURVIVAL,
	};

	EWinType m_WinType = WIN_BY_SCORE;

	// What is the determining factor to win the game.
	// Most game modes require reaching the sv_scorelimit.
	// But some also just look at who stays alive until the end.
	EWinType WinType() const { return m_WinType; }

	// custom ddnet-insta timers
	int m_UnpauseStartTick = 0;

	const char *GameStateToStr(EGameState GameState)
	{
		switch(GameState)
		{
		case IGS_WARMUP_GAME:
			return "IGS_WARMUP_GAME";
		case IGS_WARMUP_USER:
			return "IGS_WARMUP_USER";
		case IGS_START_COUNTDOWN_ROUND_START:
			return "IGS_START_COUNTDOWN_ROUND_START";
		case IGS_START_COUNTDOWN_UNPAUSE:
			return "IGS_START_COUNTDOWN_UNPAUSE";
		case IGS_GAME_PAUSED:
			return "IGS_GAME_PAUSED";
		case IGS_GAME_RUNNING:
			return "IGS_GAME_RUNNING";
		case IGS_END_ROUND:
			return "IGS_END_ROUND";
		}
		return "UNKNOWN";
	}

	bool HasEnoughPlayers() const { return (IsTeamPlay() && m_aTeamSize[TEAM_RED] > 0 && m_aTeamSize[TEAM_BLUE] > 0) || (!IsTeamPlay() && m_aTeamSize[TEAM_RED] > 1); }
	void SetGameState(EGameState GameState, int Timer = 0);

	// protected:
	struct CGameInfo
	{
		int m_MatchCurrent;
		int m_MatchNum;
		int m_ScoreLimit;
		int m_TimeLimit;
	} m_GameInfo;
	void SendGameInfo(int ClientId);
	/*
		Variable: m_GameStartTick
			Sent in snap to 0.7 clients for timer
	*/
	int m_GameStartTick;
	int m_aTeamscore[protocol7::NUM_TEAMS];

	float CalcKillDeathRatio(int Kills, int Deaths) const;

	// Get current stats as json for one player
	// this is for now only used for stats publish to http
	// in ddrace like gametypes
	void GetPlayerStatsStr(class CPlayer *pPlayer, char *pBuf, size_t Size);

	void GetRoundEndStatsStrCsv(char *pBuf, size_t Size);
	void GetRoundEndStatsStrCsvTeamPlay(char *pBuf, size_t Size);
	void GetRoundEndStatsStrCsvNoTeamPlay(char *pBuf, size_t Size);
	void PsvRowPlayer(const CPlayer *pPlayer, char *pBuf, size_t Size);
	void GetRoundEndStatsStrJson(char *pBuf, size_t Size);
	void GetRoundEndStatsStrPsv(char *pBuf, size_t Size);
	void GetRoundEndStatsStrAsciiTable(char *pBuf, size_t SizeOfBuf);
	void GetRoundEndStatsStrHttp(char *pBuf, size_t Size);
	void GetRoundEndStatsStrDiscord(char *pBuf, size_t Size);
	void GetRoundEndStatsStrFile(char *pBuf, size_t Size);
	void PublishRoundEndStatsStrFile(const char *pStr);
	void PublishRoundEndStatsStrDiscord(const char *pStr);
	void PublishRoundEndStatsStrHttp(const char *pStr);
	bool PublishRoundEndStats(bool LogStats);
	void SendRoundTopMessage(int ClientId);

	bool m_StatsPublishRequested = false;
	int m_LastStatsPublishTick = 0;

	enum
	{
		TIMER_INFINITE = -1,
		TIMER_END = 10,
	};

	virtual bool DoWincheckRound(); // returns true when the match is over

	/*
		Function: OnFlagReturn
			logs the flag return message to the console and logfile
			plays the flag return sound

		Arguments:
			pPlayer - player that touched their own flag and returned it
				  or nullptr if it was returned by despawn due to timer
				  or killtiles or falling out of the world
	*/
	virtual void OnFlagReturn(class CFlag *pFlag, class CPlayer *pPlayer) {}

	virtual void OnFlagGrab(class CFlag *pFlag) {}
	virtual void OnFlagCapture(class CFlag *pFlag, float Time, int TimeTicks) {}
	virtual void OnUpdateZcatchColorConfig() {}
	virtual void OnUpdateSpectatorVotesConfig() {}
	virtual bool DropFlag(class CCharacter *pChr) { return false; }
	virtual bool HasWinningScore(const CPlayer *pPlayer) const;

	/*
		Function: HasSuicidePenalty
			Determines if suicide by sending a kill message
			or death in the world will be punished by losing one score point

		Arguments:
			pPlayer - affected player

		Returns:
			true - to remove 1 score point on suicide
			false - to do nothing on suicide
	*/
	virtual bool HasSuicidePenalty(CPlayer *pPlayer) const;

	/*
		Variable: m_GamePauseStartTime

		gets set to time_get() when a player pauses the game
		using the ready change if sv_player_ready_mode is active

		it can then be used to track how long a game has been paused already

		it is set to -1 if the game is currently not paused
	*/
	int64_t m_GamePauseStartTime;

	// if it is greater than 0 it means in that many
	// ticks the server will be shutdown
	//
	// depends on the base pvp controller to tick
	int m_TicksUntilShutdown = 0;

	void CheckGameInfo();
	bool IsFriendlyFire(int ClientId1, int ClientId2) const;

	// get client id by in game name
	int GetCidByName(const char *pName);

	// it is safe to pass in any ClientId
	// returned value might be null
	CPlayer *GetPlayerOrNullptr(int ClientId) const;

	// only used in ctf gametypes
	class CFlag *m_apFlags[NUM_FLAGS];

	CDbInsta *m_pInstaDatabase = nullptr;

	// the ddnet-insta database connection for stats
	// which is different than ddnet's database connection
	// for ranks and points
	CDbInsta *Db() { return m_pInstaDatabase; }

	class CExtraAccountTableController *m_pExtraAccountTableController = nullptr;
	const char *m_pStatsTable = "";
	const char *StatsTable() const { return m_pStatsTable; }

	bool m_WasMysteryRound = false;
	std::vector<std::string> m_vMysteryRounds;

private:
#ifndef IN_CLASS_IGAMECONTROLLER
};
#endif
