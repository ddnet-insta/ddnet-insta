#include "server_skill.h"

#include <engine/server.h>

#include <generated/protocol.h>

#include <game/collision.h>
#include <game/mapitems.h>
#include <game/server/gamecontext.h>

#include <insta/server/gamemodes/vanilla/hide_and_seek/pickup.h>

#include <random>

CServerSkill::CServerSkill(CGameContext *pGameServer, int CooldownSeconds, int Weapon) :
	m_pGameServer(pGameServer),
	m_CooldownSeconds(CooldownSeconds),
	m_Weapon(Weapon)
{
}

bool CServerSkill::OnActivate()
{
	const int Tick = m_pGameServer->Server()->Tick();
	if(Tick < m_CooldownEndTick)
		return false;

	if(m_vSpawnPositions.empty())
		FindSpawnPositions();
	if(m_vSpawnPositions.empty())
		return false;

	RemovePickup();

	static std::mt19937 s_Engine{std::random_device{}()};
	std::uniform_int_distribution<size_t> Dist(0, m_vSpawnPositions.size() - 1);

	m_pPickup = new CHideAndSeekPickup(&m_pGameServer->m_World, POWERUP_WEAPON, m_Weapon, LAYER_GAME, 0, 0);
	m_pPickup->m_Pos = m_vSpawnPositions[Dist(s_Engine)];
	m_CooldownEndTick = Tick + m_CooldownSeconds * m_pGameServer->Server()->TickSpeed();
	return true;
}

void CServerSkill::Reset()
{
	RemovePickup();
	m_CooldownEndTick = 0;
}

void CServerSkill::RemovePickup()
{
	CGameWorld::CEntityIterator Iterator(&m_pGameServer->m_World, CGameWorld::ENTTYPE_PICKUP);
	while(CEntity *pEnt = Iterator.Next())
	{
		auto *pPickup = dynamic_cast<CHideAndSeekPickup *>(pEnt);
		if(pPickup && pPickup == m_pPickup && static_cast<CPickup *>(pPickup)->Subtype() == m_Weapon)
		{
			pPickup->Reset();
			break;
		}
	}
	m_pPickup = nullptr;
}

void CServerSkill::FindSpawnPositions()
{
	CCollision *pCol = m_pGameServer->Collision();
	const int W = pCol->GetWidth();
	const int H = pCol->GetHeight();
	std::vector<bool> vVisited(W * H, false);
	std::vector<int> vQueue;

	auto Add = [&](int x, int y) {
		if(x < 0 || y < 0 || x >= W || y >= H || vVisited[y * W + x])
			return;
		const int Index = y * W + x;
		if(pCol->CheckPoint(x * 32.0f + 16.0f, y * 32.0f + 16.0f) ||
			pCol->GetTileIndex(Index) == TILE_DEATH || pCol->GetFrontTileIndex(Index) == TILE_DEATH)
			return;
		vVisited[Index] = true;
		vQueue.push_back(Index);
	};

	auto IsSpawn = [](int Entity) { return Entity >= ENTITY_SPAWN && Entity <= ENTITY_SPAWN_BLUE; };
	for(int y = 0; y < H; y++)
		for(int x = 0; x < W; x++)
		{
			if(IsSpawn(pCol->Entity(x, y, LAYER_GAME)) || IsSpawn(pCol->GetFrontTileIndex(y * W + x) - ENTITY_OFFSET))
				Add(x, y);
		}

	for(size_t i = 0; i < vQueue.size(); i++)
	{
		const int Index = vQueue[i];
		const int X = Index % W;
		const int Y = Index / W;

		if(pCol->GetTileIndex(Index) == TILE_AIR && pCol->GetFrontTileIndex(Index) == TILE_AIR && pCol->GetSwitchType(Index) == 0)
			m_vSpawnPositions.emplace_back(X * 32.0f + 16.0f, Y * 32.0f + 16.0f);

		int Tele = pCol->IsTeleport(Index);
		if(!Tele)
			Tele = pCol->IsEvilTeleport(Index);
		if(Tele && !pCol->TeleOuts(Tele - 1).empty())
		{
			for(const vec2 &Out : pCol->TeleOuts(Tele - 1))
				Add((int)Out.x / 32, (int)Out.y / 32);
			continue;
		}

		Add(X + 1, Y);
		Add(X - 1, Y);
		Add(X, Y + 1);
		Add(X, Y - 1);
	}
}
