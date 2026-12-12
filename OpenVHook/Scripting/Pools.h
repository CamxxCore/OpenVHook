#pragma once

#include "..\OpenVHook.h"
#include "Types.h"

// Grand Theft Auto VI slot pools, located by the pool-name hash their initialiser passes to
// fwConfigManager::GetSizeOfPool.
enum class SlotPoolId
{
	Vehicles,
	Peds,
	Objects,
	Count,
};

class CPools
{
	SlotPool **				m_pSlotPools[static_cast<int>(SlotPoolId::Count)] = {};

	fwPool<EntityRef> **	m_pEntityPool = 0;
	VehiclePool ***			m_pVehiclePool = 0;
	GenericPool **			m_pPedPool = 0;
	GenericPool **			m_pObjectPool = 0;
	GenericPool **			m_pPickupsPool = 0;

	int(*m_AddressToEntity)(int64_t) = nullptr;
	
public:
	bool Initialize();

	bool InitializeSlotPools();

	SlotPool * GetSlotPool(SlotPoolId id) const {
		SlotPool ** slot = m_pSlotPools[static_cast<int>(id)];
		return slot ? *slot : nullptr;
	}

	int CollectSlotPoolHandles(SlotPoolId id, uint32_t typeCode, int * handles, int maxHandles) const;

	uint8_t * FindSlotPoolObject(int32_t handle) const;

	bool IsReady() const {
		return m_AddressToEntity && m_pEntityPool && m_pVehiclePool && m_pPedPool && m_pObjectPool && m_pPickupsPool;
	}

	inline int AddressToEntity(int64_t i) const {
		return m_AddressToEntity(i);
	}

	fwPool<EntityRef> * GetEntityPool() const {
		return *m_pEntityPool;
	}

	VehiclePool * GetVehiclePool() const {
		return **m_pVehiclePool;
	}

	GenericPool * GetPedPool() const {
		return *m_pPedPool;
	}

	GenericPool * GetObjectsPool() const {
		return *m_pObjectPool;
	}

	GenericPool * GetPickupsPool() const {
		return *m_pPickupsPool;
	}
};
