#pragma once

#include "..\OpenVHook.h"
#include "RageTypes.h"

enum class EntityKind
{
	Vehicle,
	Ped,
	Object,
	Pickup,
};

// Grand Theft Auto V entity pools.
class EntityPools
{
public:
	bool		Initialize();

	uint8_t *	FindObject(int handle) const;
	int			FindHandle(uint8_t * address) const { return m_AddressToEntity ? m_AddressToEntity(reinterpret_cast<int64_t>(address)) : 0; }
	int			CollectHandles(EntityKind kind, int * handles, int maxHandles) const;

private:
	bool IsReady() const {
		return m_AddressToEntity && m_pEntityPool && m_pVehiclePool && m_pPedPool && m_pObjectPool && m_pPickupsPool;
	}

	template<typename Pool>
	int Collect(Pool * pool, int * handles, int maxHandles) const;

	rage::five::fwPool<rage::five::fwScriptGuid> **	m_pEntityPool = nullptr;
	rage::five::sysMemPoolAllocator ***				m_pVehiclePool = nullptr;
	rage::five::fwBasePool **						m_pPedPool = nullptr;
	rage::five::fwBasePool **						m_pObjectPool = nullptr;
	rage::five::fwBasePool **						m_pPickupsPool = nullptr;

	int(*m_AddressToEntity)(int64_t) = nullptr;
};

// Grand Theft Auto VI's entity pools, in the table the title indexes with the type code of an entity index. The title has
// no pickup pool of its own.
class SlotPools
{
public:
	bool		Initialize();

	// Null for a kind without a pool and before the title has made its pools.
	const rage::six::fwSlotPool *	Get(EntityKind kind) const;

private:
	rage::six::fwSlotPool **	m_table = nullptr;
};
