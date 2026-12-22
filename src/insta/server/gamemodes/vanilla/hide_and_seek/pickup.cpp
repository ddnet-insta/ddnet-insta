#include "pickup.h"

#include <game/server/entities/character.h>
#include <game/server/entities/pickup.h>

#include <generated/protocol.h>

#include <game/client/pickup_data.h>
#include <game/collision.h>
#include <game/mapitems.h>

CHideAndSeekPickup::CHideAndSeekPickup(CGameWorld *pGameWorld, int Type, int SubType, int Layer, int Number, int Flags) :
	CPickup(pGameWorld, Type, SubType, Layer, Number, Flags)
{
}

void CHideAndSeekPickup::Reset()
{
	m_MarkedForDestroy = true;
}


void CHideAndSeekPickup::Tick()
{
	if(m_Taken)
		return;
	CPickup::Tick(); // выдаёт оружие
	CEntity *pEnt;
	if(GameWorld()->FindEntities(m_Pos, GetProximityRadius() + ms_CollisionExtraSize, &pEnt, 1, CGameWorld::ENTTYPE_CHARACTER))
		m_Taken = true;
}

void CHideAndSeekPickup::TickPaused()
{
}

void CHideAndSeekPickup::Snap(int SnappingClient)
{
	if(!m_Taken)
		CPickup::Snap(SnappingClient);
}
