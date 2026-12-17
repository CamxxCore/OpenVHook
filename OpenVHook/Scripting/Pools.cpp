#include "Pools.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\Log.h"

#include <stdio.h>

using namespace Utility;
using namespace rage;

bool EntityPools::Initialize()
{
	LOG_PRINT("Initializing Pools...");

	m_AddressToEntity = FindPattern<int(int64_t)>("addressToEntity", "48 8B F9 48 83 C1 10 33 DB E8 ? ? ? ? 48 85 C0 75", -21);
	m_pPedPool = FindPatternDispl<five::fwBasePool *>("pedPool", "48 8B 05 ? ? ? ? 41 0F BF C8 0F BF 40 10", 3);
	m_pObjectPool = FindPatternDispl<five::fwBasePool *>("objectPool", "48 8B 05 ? ? ? ? 8B 78 10 85 FF", 3);
	m_pPickupsPool = FindPatternDispl<five::fwBasePool *>("pickupsPool", "4C 8B 05 ? ? ? ? 40 8A F2 8B E9", 3);
	m_pVehiclePool = FindPatternDispl<five::sysMemPoolAllocator **>("vehiclePool", "48 8B 05 ? ? ? ? F3 0F 59 F6 48 8B 08", 3);
	// AddressToEntity computes the slot from the pool base and stride.
	m_pEntityPool = FindPatternDispl<five::fwPool<five::fwScriptGuid> *>("entityPool", "4C 8B 05 ? ? ? ? 49 2B 00 49 63 48 14 48 99 48 F7 F9", 3);

	if (!IsReady()) {
		return false;
	}

	LOG_PRINT("Pool Init Finished");
	return true;
}

uint8_t * EntityPools::FindObject(int handle) const
{
	if (!IsReady() || handle == -1) {
		return nullptr;
	}

	const five::fwPool<five::fwScriptGuid> * entityPool = *m_pEntityPool;
	const int index = handle >> 8;

	if (index >= 0 && index < entityPool->m_nSize && entityPool->m_aFlags[index] == (handle & 0xFF)) {
		return static_cast<uint8_t *>(entityPool->GetSlot(index)->m_pBase);
	}

	return nullptr;
}

template<typename Pool>
int EntityPools::Collect(Pool * pool, int * handles, int maxHandles) const
{
	const int slots = pool->GetSize();

	int count = 0;
	for (int i = 0; i < slots && count < maxHandles; i++) {

		if (uint64_t address = pool->GetAddress(i)) {
			if (int entity = m_AddressToEntity(address)) {
				handles[count++] = entity;
			}
		}
	}

	return count;
}

int EntityPools::CollectHandles(EntityKind kind, int * handles, int maxHandles) const
{
	if (!IsReady()) {
		return 0;
	}

	switch (kind) {
		case EntityKind::Vehicle:	return Collect(**m_pVehiclePool, handles, maxHandles);
		case EntityKind::Ped:		return Collect(*m_pPedPool, handles, maxHandles);
		case EntityKind::Object:	return Collect(*m_pObjectPool, handles, maxHandles);
		case EntityKind::Pickup:	return Collect(*m_pPickupsPool, handles, maxHandles);
	}

	return 0;
}

bool SlotPools::Initialize()
{
	// The title's count of every pool in use: it loads each entry of the table in turn, the first one here.
	m_table = FindPatternDispl<six::fwSlotPool *>("entityPoolTable", "00 00 00 00 48 8B 05 ? ? ? ? 48 85 C0 74 14 8B 48 0C 8B 40 10 48 C1 E1 20", 7);
	return m_table != nullptr;
}

const six::fwSlotPool * SlotPools::Get(EntityKind kind) const
{
	static const uint32_t TypeCodes[] = { six::ScriptHandle::TypeVehicle, six::ScriptHandle::TypePed, six::ScriptHandle::TypeObject };

	return m_table != nullptr && kind < EntityKind::Pickup ? m_table[TypeCodes[static_cast<int>(kind)]] : nullptr;
}
