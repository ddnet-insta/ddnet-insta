#include <base/mem.h>
#include <base/types.h>

#include <engine/engine.h>
#include <engine/http.h>
#include <engine/kernel.h>
#include <engine/message.h>
#include <engine/server/databases/connection.h>
#include <engine/server/databases/connection_pool.h>
#include <engine/server/server.h>
#include <engine/shared/config.h>
#include <engine/storage.h>

#include <generated/protocol.h>

#include <game/mapitems.h>
#include <game/mapitems_insta.h>
#include <game/server/entities/character.h>
#include <game/server/gamecontext.h>
#include <game/server/gamecontroller.h>
#include <game/server/gameworld.h>
#include <game/server/player.h>
#include <game/version.h>

#include <gtest/gtest.h>
#include <insta/server/entities/text/laser.h>
#include <insta/server/entities/text/projectile.h>
#include <insta/server/gamemodes/base_pvp/base_pvp.h>
#include <insta/server/skin_info_manager.h>
#include <test/test.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <random>
#include <vector>

class CInstaTestServer : public CServer
{
public:
	void SetTestTick(int Tick) { m_CurrentGameTick = Tick; }
	bool m_CaptureSkinChanges = false;
	std::vector<int> m_vSkinChangeRecipients;

	int SendMsg(CMsgPacker *pMsg, int Flags, int ClientId) override
	{
		if(m_CaptureSkinChanges && pMsg->m_NoTranslate && !pMsg->m_System && pMsg->m_MsgId == protocol7::NETMSGTYPE_SV_SKINCHANGE)
		{
			CUnpacker Unpacker;
			Unpacker.Reset(pMsg->Data(), pMsg->Size());
			if(Unpacker.GetInt() == 0)
			{
				EXPECT_EQ(Flags, MSGFLAG_VITAL | MSGFLAG_NORECORD);
				m_vSkinChangeRecipients.push_back(ClientId);
			}
			return 0;
		}
		return CServer::SendMsg(pMsg, Flags, ClientId);
	}
};

class InstaGameWorld : public ::testing::Test // NOLINT(readability-identifier-naming)
{
public:
	IGameServer *m_pGameServer = nullptr;
	CInstaTestServer *m_pServer = nullptr;
	std::unique_ptr<IKernel> m_pKernel;
	CTestInfo m_TestInfo;
	std::unique_ptr<IStorage> m_pStorage;
	CConfig m_ConfigBackup;

	CGameContext *GameServer() // NOLINT(readability-make-member-function-const)
	{
		return (CGameContext *)m_pGameServer;
	}

	explicit InstaGameWorld(const char *pGameType = nullptr)
	{
		m_ConfigBackup = g_Config;

		m_pServer = new CInstaTestServer;

		m_pKernel = std::unique_ptr<IKernel>(IKernel::Create());
		m_pKernel->RegisterInterface(m_pServer);

		IEngine *pEngine = CreateTestEngine(GAME_NAME);
		m_pKernel->RegisterInterface(pEngine);

		m_TestInfo.m_DeleteTestStorageFilesOnSuccess = true;
		m_pStorage = m_TestInfo.CreateTestStorage();
		EXPECT_NE(m_pStorage, nullptr);
		m_pKernel->RegisterInterface(m_pStorage.get(), false);

		IConsole *pConsole = CreateConsole(CFGFLAG_SERVER | CFGFLAG_ECON).release();
		m_pKernel->RegisterInterface(pConsole);

		IConfigManager *pConfigManager = CreateConfigManager();
		m_pKernel->RegisterInterface(pConfigManager);

		IEngineHttp *pEngineHttp = CreateEngineHttp();
		m_pKernel->RegisterInterface(pEngineHttp); // IEngineHttp
		m_pKernel->RegisterInterface(static_cast<IHttp *>(pEngineHttp), false);

		IEngineAntibot *pEngineAntibot = CreateEngineAntibot();
		m_pKernel->RegisterInterface(pEngineAntibot);
		m_pKernel->RegisterInterface(static_cast<IAntibot *>(pEngineAntibot), false);

		m_pGameServer = CreateGameServer();
		m_pKernel->RegisterInterface(m_pGameServer);

		pEngine->Init();
		pConsole->Init();
		pConfigManager->Init();
		if(pGameType)
			str_copy(g_Config.m_SvGametype, pGameType);

		m_pServer->RegisterCommands();

		EXPECT_NE(m_pServer->LoadMap("coverage"), 0);

		m_pServer->m_RunServer = CServer::RUNNING;

		m_pServer->m_AuthManager.Init();

		{
			int Size = GameServer()->PersistentClientDataSize();
			for(auto &Client : m_pServer->m_aClients)
			{
				Client.m_HasPersistentData = false;
				Client.m_pPersistentData = malloc(Size);
			}
		}
		m_pServer->m_pPersistentData = malloc(GameServer()->PersistentDataSize());
		EXPECT_NE(m_pServer->LoadMap("coverage"), 0);

		EXPECT_TRUE(pEngineHttp->Init(std::chrono::seconds{2})) << "Failed to initialize the HTTP client";

		m_pServer->m_NetServer.SetCallbacks(
			CServer::NewClientCallback,
			CServer::NewClientNoAuthCallback,
			CServer::ClientRejoinCallback,
			CServer::DelClientCallback, m_pServer);

		m_pServer->m_Econ.Init(m_pServer->Config(), m_pServer->Console(), &m_pServer->m_ServerBan);

		m_pServer->m_Fifo.Init(m_pServer->Console(), m_pServer->Config()->m_SvInputFifo, CFGFLAG_SERVER);
		m_pServer->Antibot()->Init();
		GameServer()->OnInit(nullptr);
		m_pServer->ReadAnnouncementsFile();
		m_pServer->InitMaplist();
	}

	~InstaGameWorld() override
	{
		m_pServer->m_Econ.Shutdown();
		m_pServer->m_Fifo.Shutdown();
		m_pGameServer->OnShutdown(nullptr);
		m_pServer->DbPool()->OnShutdown();

		g_Config = m_ConfigBackup;
	}
};

TEST_F(InstaGameWorld, InstaFngSpikeSamplesMatchLegacy)
{
	constexpr int aSpikes[] = {
		TILE_FNG_SPIKE_RED, TILE_FNG_SPIKE_BLUE, TILE_FNG_SPIKE_NORMAL,
		TILE_FNG_SPIKE_GOLD, TILE_FNG_SPIKE_GREEN, TILE_FNG_SPIKE_PURPLE};
	CNetObj_PlayerInput Input = {};
	CCharacter *pChr = new(0) CCharacter(&GameServer()->m_World, Input);
	GameServer()->m_World.InsertEntity(pChr);
	CCollision *pCollision = GameServer()->Collision();
	const int Width = pCollision->GetWidth(), Height = pCollision->GetHeight();
	ASSERT_GE(Width, 2);
	ASSERT_GE(Height, 2);
	// The mutable collision map belongs to this isolated world.
	CTile *pGame = const_cast<CTile *>(pCollision->GameLayer());
	CTile *pFront = const_cast<CTile *>(pCollision->FrontLayer());
	ASSERT_NE(pGame, nullptr);
	auto Legacy = [&]() {
		int ClosestTile = 0;
		float ClosestDistance = 1000;
		for(int Spike : aSpikes)
		{
			float Dist = pChr->DistToTouchingTile(Spike);
			if(Dist > 1000 || Dist > ClosestDistance)
				continue;
			ClosestDistance = Dist;
			ClosestTile = Spike;
		}
		return ClosestTile;
	};
	std::mt19937 Rng(12345);
	constexpr int aTiles[] = {0, 1, 3, 7, 8, 9, 10, 14, 15, 255};
	for(int i = 0; i < 128; ++i)
	{
		for(int j = 0; j < Width * Height; ++j)
		{
			pGame[j].m_Index = aTiles[Rng() % std::size(aTiles)];
			if(pFront)
				pFront[j].m_Index = aTiles[Rng() % std::size(aTiles)];
		}
		for(int j = 0; j < 256; ++j)
		{
			pChr->m_Pos = vec2(float(int(Rng() % (Width * 64 + 128)) - 64) / 2.0f,
				float(int(Rng() % (Height * 64 + 128)) - 64) / 2.0f);
			EXPECT_EQ(pChr->ClosestTouchingFngSpike(), Legacy()) << pChr->m_Pos.x << "," << pChr->m_Pos.y;
		}
	}
	for(int j = 0; j < Width * Height; ++j)
	{
		pGame[j].m_Index = 0;
		if(pFront)
			pFront[j].m_Index = 0;
	}
	pChr->m_Pos = vec2(32, 32);
	pGame[0].m_Index = TILE_FNG_SPIKE_RED;
	pGame[1].m_Index = TILE_FNG_SPIKE_PURPLE;
	EXPECT_EQ(Legacy(), TILE_FNG_SPIKE_PURPLE);
	EXPECT_EQ(pChr->ClosestTouchingFngSpike(), Legacy());
	pGame[1].m_Index = 0;
	if(pFront)
	{
		pFront[1].m_Index = TILE_FNG_SPIKE_PURPLE;
		EXPECT_EQ(Legacy(), TILE_FNG_SPIKE_PURPLE);
		EXPECT_EQ(pChr->ClosestTouchingFngSpike(), Legacy());
	}
}

TEST_F(InstaGameWorld, InstaTextGeometryAndIdRelease)
{
	const vec2 Origin(120, 200);
	auto *pFull = new CLaserText(&GameServer()->m_World, CClientMask().set(0), Origin, 50, "A f!");
	ASSERT_GT(pFull->m_vData.size(), 3u);
	std::array<vec2, 3> aPositions;
	for(size_t i = 0; i < aPositions.size(); ++i)
		aPositions[i] = pFull->m_vData[i].m_Pos;
	const float Center = pFull->m_CenterX;
	// First three pixels of the legacy 'A' glyph, before the horizontal centering step.
	EXPECT_EQ(aPositions[0], Origin + vec2(16.0f * 0.70f, 0));
	EXPECT_EQ(aPositions[1], Origin + vec2(2.0f * 16.0f * 0.70f, 0));
	EXPECT_EQ(aPositions[2], Origin + vec2(0, 16.0f * 0.70f));
	EXPECT_FLOAT_EQ(Center, ((4.75f + 1.65f + 4.75f + 1.75f) * 16.0f * 0.70f) / 2.0f);
	pFull->Reset();
	pFull->Destroy();
	m_pServer->m_IdPool.TimeoutIds();

	// Exhaust the actual snap pool, then expose only three IDs.
	std::vector<int> vReserved;
	while(auto Id = m_pServer->SnapNewId())
		vReserved.push_back(*Id);
	ASSERT_GE(vReserved.size(), 3u);
	std::array<int, 3> aReleased;
	for(auto &Id : aReleased)
	{
		Id = vReserved.back();
		vReserved.pop_back();
		m_pServer->SnapFreeId(Id);
	}
	m_pServer->m_IdPool.TimeoutIds();
	auto *pPartial = new CLaserText(&GameServer()->m_World, CClientMask().set(0), Origin, 50, "A f!");
	ASSERT_EQ(pPartial->m_vData.size(), 3u);
	EXPECT_FLOAT_EQ(pPartial->m_CenterX, Center);
	std::array<int, 3> aActualIds;
	for(size_t i = 0; i < aPositions.size(); ++i)
	{
		EXPECT_EQ(pPartial->m_vData[i].m_Pos, aPositions[i]);
		aActualIds[i] = pPartial->m_vData[i].m_Id;
	}
	pPartial->Reset();
	pPartial->Destroy();
	m_pServer->m_IdPool.TimeoutIds();
	std::array<int, 3> aReused;
	for(auto &Id : aReused)
	{
		auto Reused = m_pServer->SnapNewId();
		ASSERT_TRUE(Reused.has_value());
		Id = *Reused;
	}
	std::sort(aReleased.begin(), aReleased.end());
	std::sort(aActualIds.begin(), aActualIds.end());
	std::sort(aReused.begin(), aReused.end());
	EXPECT_EQ(aActualIds, aReleased);
	EXPECT_EQ(aReused, aReleased);
	for(int Id : aReused)
		m_pServer->SnapFreeId(Id);
	for(int Id : vReserved)
		m_pServer->SnapFreeId(Id);
}

TEST_F(InstaGameWorld, InstaProjectileTextSnapshotParity)
{
	GameServer()->CreatePlayer(0, TEAM_GAME, true, -1);
	CPlayer *pPlayer = GameServer()->m_apPlayers[0];
	ASSERT_NE(pPlayer, nullptr);
	pPlayer->m_ShowAll = false;
	pPlayer->m_ViewPos = vec2(0, 0);
	pPlayer->m_NetworkClipRadius = vec2(100, 100);
	auto *pText = new CProjectileText(&GameServer()->m_World, CClientMask().set(0), vec2(0, 0), 50, "MMMMMMMMMMMMMMMMMMMMMMMMMMMMMMM");
	ASSERT_GE(pText->m_vData.size(), 135u);
	const int OriginalTick = m_pServer->Tick();
	for(int Parity : {0, 1})
	{
		m_pServer->SetTestTick((OriginalTick & ~1) | Parity);
		for(bool Sixup : {false, true})
		{
			auto &Builder = m_pServer->m_SnapshotBuilder;
			CSnapshotBuffer Expected, Actual, Empty, Masked;
			Builder.Init(Sixup);
			int Idx = 0;
			for(const auto &Data : pText->m_vData)
			{
				const vec2 Pos = Data.m_Pos - vec2(pText->m_CenterX, 0);
				if(pText->NetworkClipped(0, Pos))
					continue;
				if(((Idx++ + m_pServer->Tick()) & 1) != 0)
					continue;
				CNetObj_DDNetProjectile Proj{};
				Proj.m_X = round_to_int(Pos.x * 100.0f);
				Proj.m_Y = round_to_int(Pos.y * 100.0f);
				Proj.m_Type = WEAPON_HAMMER;
				Proj.m_Owner = -1;
				GameServer()->Server()->SnapNewItem(Data.m_Id, Proj);
			}
			EXPECT_GT(Idx, 0);
			EXPECT_LT(size_t(Idx), pText->m_vData.size());
			const int ExpectedSize = Builder.Finish(&Expected);
			Builder.Init(Sixup);
			pText->Snap(0);
			const int ActualSize = Builder.Finish(&Actual);
			ASSERT_EQ(ActualSize, ExpectedSize);
			EXPECT_EQ(mem_comp(Expected.m_aData, Actual.m_aData, ActualSize), 0);
			Builder.Init(Sixup);
			const int EmptySize = Builder.Finish(&Empty);
			Builder.Init(Sixup);
			pText->Snap(1);
			const int MaskedSize = Builder.Finish(&Masked);
			ASSERT_EQ(MaskedSize, EmptySize);
			EXPECT_EQ(mem_comp(Empty.m_aData, Masked.m_aData, MaskedSize), 0);
		}
	}
	m_pServer->SetTestTick(OriginalTick);
	pText->Reset();
	pText->Destroy();
}

TEST_F(InstaGameWorld, InstaLaserTextSnapshotParity)
{
	GameServer()->CreatePlayer(0, TEAM_GAME, true, -1);
	CPlayer *pPlayer = GameServer()->m_apPlayers[0];
	ASSERT_NE(pPlayer, nullptr);
	pPlayer->m_ShowAll = false;
	pPlayer->m_ViewPos = vec2(0, 0);
	pPlayer->m_NetworkClipRadius = vec2(70, 100);
	auto *pText = new CLaserText(&GameServer()->m_World, CClientMask().set(0), vec2(0, 0), 50, "A f! A f!");
	for(bool Sixup : {false, true})
	{
		auto &Builder = m_pServer->m_SnapshotBuilder;
		CSnapshotBuffer Expected, Actual;
		Builder.Init(Sixup);
		size_t Count = 0;
		for(const auto &Data : pText->m_vData)
		{
			const vec2 Pos = Data.m_Pos - vec2(pText->m_CenterX, 0);
			if(pText->NetworkClipped(0, Pos))
				continue;
			CNetObj_DDNetLaser Obj{};
			Obj.m_ToX = Obj.m_FromX = (float)Pos.x;
			Obj.m_ToY = Obj.m_FromY = (float)Pos.y;
			Obj.m_StartTick = m_pServer->Tick();
			Obj.m_Owner = -1;
			Obj.m_Type = LASERTYPE_RIFLE;
			Obj.m_Flags = LASERFLAG_NO_PREDICT;
			GameServer()->Server()->SnapNewItem(Data.m_Id, Obj);
			Count++;
		}
		EXPECT_GT(Count, 0u);
		EXPECT_LT(Count, pText->m_vData.size());
		const int ExpectedSize = Builder.Finish(&Expected);
		Builder.Init(Sixup);
		pText->Snap(0);
		const int ActualSize = Builder.Finish(&Actual);
		ASSERT_EQ(ActualSize, ExpectedSize);
		EXPECT_EQ(mem_comp(Expected.m_aData, Actual.m_aData, ActualSize), 0);
	}
	pText->Reset();
	pText->Destroy();
}

TEST(InstaSkinInfo, CachePreservesPriorityAndExplicitValues)
{
	CSkinInfoManager Manager;
	CTeeInfo Info{};
	str_copy(Info.m_aSkinName, "default");
	Info.m_ColorBody = 123;
	Info.m_ColorFeet = 456;
	Info.m_UseCustomColor = true;
	str_copy(Info.m_aaSkinPartNames[protocol7::SKINPART_BODY], "standard");
	str_copy(Info.m_aaSkinPartNames[protocol7::SKINPART_EYES], "negative");
	Manager.SetUserChoice(Info);
	Manager.OnSendNetMessage7();
	EXPECT_FALSE(Manager.NeedsNetMessage7());
	Manager.SetColorBody(ESkinPrio::LOW, 42);
	Manager.SetColorBody(ESkinPrio::RAINBOW, 99);
	Manager.SetColorBody(ESkinPrio::HIGH, 0);
	Manager.SetUseCustomColor(ESkinPrio::HIGH, false);
	Manager.SetSkinName(ESkinPrio::HIGH, "");
	EXPECT_EQ(Manager.TeeInfoRef().m_ColorBody, 0);
	EXPECT_FALSE(Manager.TeeInfoRef().m_UseCustomColor);
	EXPECT_STREQ(Manager.TeeInfoRef().m_aSkinName, "");
	EXPECT_STREQ(Manager.TeeInfoRef().m_aaSkinPartNames[protocol7::SKINPART_EYES], "negative");
	const CTeeInfo Snapshot = Manager.TeeInfo();
	Manager.OnSendNetMessage7();
	for(int i = 0; i < 10; ++i)
	{
		Manager.SetColorBody(ESkinPrio::HIGH, 0);
		Manager.SetSkinName(ESkinPrio::HIGH, "");
		Manager.SetUseCustomColor(ESkinPrio::HIGH, false);
		Manager.UnsetColorFeet(ESkinPrio::HIGH);
		EXPECT_FALSE(Manager.NeedsNetMessage7());
	}
	Manager.UnsetAll(ESkinPrio::HIGH);
	EXPECT_TRUE(Manager.NeedsNetMessage7());
	EXPECT_EQ(Manager.TeeInfoRef().m_ColorBody, 99);
	EXPECT_EQ(Snapshot.m_ColorBody, 0);
	EXPECT_TRUE(Manager.TeeInfoRef().m_UseCustomColor);
	Manager.UnsetAll(ESkinPrio::RAINBOW);
	EXPECT_EQ(Manager.TeeInfoRef().m_ColorBody, 42);
	Manager.UnsetAll(ESkinPrio::LOW);
	EXPECT_EQ(Manager.TeeInfoRef().m_ColorBody, 123);
	EXPECT_STREQ(Manager.TeeInfoRef().m_aaSkinPartNames[protocol7::SKINPART_BODY], "standard");
	Manager.OnSendNetMessage7();
	str_copy(Info.m_aaSkinPartNames[protocol7::SKINPART_EYES], "standard");
	Manager.SetUserChoice(Info);
	EXPECT_FALSE(Manager.NeedsNetMessage7()); // Existing comparator checks 0.6 fields only.
	EXPECT_STREQ(Manager.TeeInfoRef().m_aaSkinPartNames[protocol7::SKINPART_EYES], "standard");
}

TEST_F(InstaGameWorld, InstaWinningScoreIncludesTiesAndSpectators)
{
	ASSERT_FALSE(GameServer()->m_pController->IsTeamPlay());
	GameServer()->CreatePlayer(0, TEAM_GAME, true, -1);
	GameServer()->CreatePlayer(1, TEAM_GAME, true, -1);
	GameServer()->CreatePlayer(2, TEAM_SPECTATORS, true, -1);
	auto *pController = GameServer()->m_pController;
	auto *pFirst = GameServer()->m_apPlayers[0];
	auto *pSecond = GameServer()->m_apPlayers[1];
	auto *pSpectator = GameServer()->m_apPlayers[2];
	ASSERT_NE(pFirst, nullptr);
	ASSERT_NE(pSecond, nullptr);
	ASSERT_NE(pSpectator, nullptr);
	pFirst->m_Score = -1;
	EXPECT_FALSE(pController->HasWinningScore(pFirst));
	pFirst->m_Score = 0;
	EXPECT_FALSE(pController->HasWinningScore(pFirst));
	pFirst->m_Score = 3;
	pSecond->m_Score = 3;
	EXPECT_TRUE(pController->HasWinningScore(pFirst));
	EXPECT_TRUE(pController->HasWinningScore(pSecond));
	pSpectator->m_Score = 4;
	EXPECT_FALSE(pController->HasWinningScore(pFirst));
	pSpectator->m_Score = 3;
	EXPECT_TRUE(pController->HasWinningScore(pFirst));
}

class CInstaDdRaceWorld : public InstaGameWorld
{
public:
	CInstaDdRaceWorld() :
		InstaGameWorld("ddrace")
	{
	}
};

TEST_F(CInstaDdRaceWorld, RainbowRecipientsAndInvocationScope)
{
	ASSERT_FALSE(GameServer()->m_pController->IsTeamPlay());
	for(int i = 0; i < 6; ++i)
	{
		GameServer()->CreatePlayer(i, i == 5 ? int(TEAM_SPECTATORS) : int(TEAM_GAME), true, -1);
		// CreatePlayer bypasses the connection setup that maps the source to a Sixup ID.
		auto &Client = m_pServer->m_aClients[i];
		Client.Reset();
		Client.m_Sixup = i != 0 && i != 4;
		Client.m_aIdMap[0] = 0;
		Client.m_aReverseIdMap[0] = 0;
	}
	CPlayer *pSource = GameServer()->m_apPlayers[0];
	ASSERT_NE(pSource, nullptr);
	pSource->ForceSpawn(vec2(0, 0));
	ASSERT_NE(pSource->GetCharacter(), nullptr);
	pSource->Rainbow(true);
	const vec2 Near = pSource->GetCharacter()->GetPos();
	for(int i = 0; i < 6; ++i)
	{
		CPlayer *pPlayer = GameServer()->m_apPlayers[i];
		ASSERT_NE(pPlayer, nullptr);
		pPlayer->m_ShowAll = false;
		pPlayer->m_PlayerFlags = i == 3 ? PLAYERFLAG_SCOREBOARD : 0;
		pPlayer->m_ViewPos = Near + vec2(i == 1 || i == 4 ? 0 : 10000, 0);
		pPlayer->m_NetworkClipRadius = vec2(100, 100);
	}
	const int OriginalTick = m_pServer->Tick();
	m_pServer->SetTestTick((OriginalTick + 3) & ~3);
	m_pServer->m_CaptureSkinChanges = true;
	auto Check = [&](int SourceScore, int SpectatorScore, const std::vector<int> &vExpected) {
		pSource->m_Score = SourceScore;
		GameServer()->m_apPlayers[5]->m_Score = SpectatorScore;
		pSource->RainbowTick();
		m_pServer->m_vSkinChangeRecipients.clear();
		GameServer()->m_pController->Tick();
		EXPECT_EQ(m_pServer->m_vSkinChangeRecipients, vExpected);
	};
	GameServer()->m_apPlayers[1]->m_Score = 3;
	Check(0, 0, {1, 3});
	Check(3, 0, {1, 2, 3, 5}); // tie is a win
	Check(3, 4, {1, 3}); // spectator score still counts
	Check(5, 4, {1, 2, 3, 5}); // winner lookup is fresh on each invocation
	m_pServer->m_CaptureSkinChanges = false;
	m_pServer->SetTestTick(OriginalTick);
}

class CInstaDmWorld : public InstaGameWorld
{
public:
	CInstaDmWorld() :
		InstaGameWorld("dm")
	{
	}
};

TEST_F(CInstaDmWorld, SmartChatMatchesLegacyCounts)
{
	auto *pController = dynamic_cast<CGameControllerBasePvp *>(GameServer()->m_pController);
	ASSERT_NE(pController, nullptr);
	for(int i = 0; i < 4; ++i)
		GameServer()->CreatePlayer(i, i < 2 ? int(TEAM_GAME) : int(TEAM_SPECTATORS), true, -1);
	for(int State = 0; State < 256; ++State)
	{
		int Afks = 0;
		for(int i = 0; i < 4; ++i)
		{
			CPlayer *pPlayer = GameServer()->m_apPlayers[i];
			ASSERT_NE(pPlayer, nullptr);
			pPlayer->m_IsCompetitiveAfk = (State >> (i * 2)) & 1;
			pPlayer->m_IsDead = (State >> (i * 2 + 1)) & 1;
			if(pPlayer->m_IsCompetitiveAfk && pPlayer->GetTeam() != TEAM_SPECTATORS)
				Afks++;
		}
		const int Active = pController->NumActivePlayers();
		for(int FreeSlots = 0; FreeSlots < 2; ++FreeSlots)
		{
			g_Config.m_SvSpectatorSlots = m_pServer->MaxClients() - Active - FreeSlots;
			const bool Expected = Active < 2 || (Afks > 1 && FreeSlots);
			EXPECT_EQ(pController->DetectedCasualRound(), Expected);
		}
	}
	// A casual round with muted chat must reopen it exactly as before.
	ASSERT_EQ(m_pServer->Tick() % 10, 0);
	g_Config.m_SvSpectatorSlots = 0;
	for(int i = 0; i < 2; ++i)
		GameServer()->m_apPlayers[i]->m_IsCompetitiveAfk = true;
	ASSERT_TRUE(pController->DetectedCasualRound());
	for(int ChatMode : {0, 1, 2})
	{
		g_Config.m_SvTournamentChat = ChatMode;
		pController->SmartChatTick();
		EXPECT_EQ(g_Config.m_SvTournamentChat, 0);
	}
}
