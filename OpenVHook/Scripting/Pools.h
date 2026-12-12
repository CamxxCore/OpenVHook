#pragma once

#include "..\OpenVHook.h"
#include "Types.h"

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
	int			CollectHandles(EntityKind kind, int * handles, int maxHandles) const;

private:
	bool IsReady() const {
		return m_AddressToEntity && m_pEntityPool && m_pVehiclePool && m_pPedPool && m_pObjectPool && m_pPickupsPool;
	}

	template<typename Pool>
	int Collect(Pool * pool, int * handles, int maxHandles) const;

	fwPool<EntityRef> **	m_pEntityPool = nullptr;
	VehiclePool ***			m_pVehiclePool = nullptr;
	GenericPool **			m_pPedPool = nullptr;
	GenericPool **			m_pObjectPool = nullptr;
	GenericPool **			m_pPickupsPool = nullptr;

	int(*m_AddressToEntity)(int64_t) = nullptr;
};

// Grand Theft Auto VI slot pools, located by the pool-name hash their initialiser passes to
// fwConfigManager::GetSizeOfPool. The title has no pickup pool of its own.
class SlotPools
{
public:
	bool		Initialize();

	uint8_t *	FindObject(int32_t handle) const;
	int			CollectHandles(EntityKind kind, int * handles, int maxHandles) const;

private:
	const SlotPool * Get(EntityKind kind) const {
		SlotPool ** slot = kind < EntityKind::Pickup ? m_pSlotPools[static_cast<int>(kind)] : nullptr;
		return slot ? *slot : nullptr;
	}

	SlotPool **	m_pSlotPools[static_cast<int>(EntityKind::Pickup)] = {};
};
