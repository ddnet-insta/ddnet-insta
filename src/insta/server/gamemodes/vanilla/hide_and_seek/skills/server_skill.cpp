#include <game/server/gamecontext.h>
#include <game/server/gamecontroller.h>

#include <base/log.h>

#include <game/mapitems.h>

#include "server_skill.h"
#include <insta/server/gamemodes/vanilla/hide_and_seek/pickup.h>

#include <engine/server.h>

#include <game/collision.h>

#include <random>
#include <vector>

CServerSkill::CServerSkill(class CGameContext *pGameServer, int CooldownSeconds, int Weapon) :
	m_pGameServer(pGameServer),
	m_CooldownSeconds(CooldownSeconds),
	m_Weapon(Weapon)
{

}

bool CServerSkill::OnActivate()
{
	if(m_pPickup && m_pPickup->MarkedForDestroy())
		m_pPickup = nullptr;

	const int Tick = GameServer()->Server()->Tick();
	if(IsExpired() || Tick < m_CooldownEndTick)
		return false;

	if(!Activate())
		return false;

	m_CooldownTicks = m_CooldownSeconds * GameServer()->Server()->TickSpeed();
	m_CooldownEndTick = Tick + m_CooldownTicks;

	return false;
}

bool CServerSkill::Activate()
{
	if(m_pPickup)
	{
		m_pPickup->Reset();
		m_pPickup = nullptr;
		return false;
	}


	const auto Pos = RandomAirPos();
	if(Pos.has_value())
	{
		int PickupFlags = 0;
		m_pPickup = new CHideAndSeekPickup(&GameServer()->m_World, POWERUP_WEAPON, m_Weapon, LAYER_GAME, 1, PickupFlags);
		m_pPickup->m_Pos = Pos.value();	
		return true;
	}

	return false;
}

std::optional<vec2> CServerSkill::RandomAirPos()
{
	CCollision *pCol = GameServer()->Collision();
	std::vector<vec2> vAir;

	const std::vector<bool> vReachable = ReachableTiles(pCol);

	for(int y = 0; y < pCol->GetHeight(); y++)
	{
		for(int x = 0; x < pCol->GetWidth(); x++)
		{
			const int Index = y * pCol->GetWidth() + x;
			if(vReachable[Index] && pCol->GetTileIndex(Index) == TILE_AIR && pCol->GetFrontTileIndex(Index) == TILE_AIR && pCol->GetSwitchType(Index) == 0)
				vAir.emplace_back(x * 32.0f + 16.0f, y * 32.0f + 16.0f);
		}
	}

	if(vAir.empty())
		return std::nullopt;

	static std::mt19937 s_Engine{std::random_device{}()};
	std::uniform_int_distribution<size_t> Dist(0, vAir.size() - 1);
	return vAir[Dist(s_Engine)];
}

std::vector<bool> CServerSkill::ReachableTiles(CCollision *pCol)
{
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

	for(int y = 0; y < H; y++)
		for(int x = 0; x < W; x++)
		{
			const int Entity = pCol->Entity(x, y, LAYER_GAME);
			if(Entity >= ENTITY_SPAWN && Entity <= ENTITY_SPAWN_BLUE)
				Add(x, y);
		}

	for(size_t i = 0; i < vQueue.size(); i++)
	{
		const int Index = vQueue[i];

		int Tele = pCol->IsTeleport(Index);
		if(!Tele)
			Tele = pCol->IsEvilTeleport(Index);
		if(Tele && !pCol->TeleOuts(Tele - 1).empty())
		{
			for(const vec2 &Out : pCol->TeleOuts(Tele - 1))
				Add((int)Out.x / 32, (int)Out.y / 32);
			continue;
		}

		const int X = Index % W;
		const int Y = Index / W;
		Add(X + 1, Y);
		Add(X - 1, Y);
		Add(X, Y + 1);
		Add(X, Y - 1);
	}

	return vVisited;
}

float CServerSkill::CooldownProgress(int Tick) const
{
	if(m_CooldownTicks <= 0)
		return 1.0f;
	return std::clamp(1.0f - (m_CooldownEndTick - Tick) / (float)m_CooldownTicks, 0.0f, 1.0f);
}

bool CServerSkill::IsExpired() const
{
	return false;
}
