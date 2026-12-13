#include "Pools.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\Log.h"

using namespace Utility;
using namespace rage;

bool EntityPools::Initialize()
{
	LOG_PRINT("Initializing Pools...");

	m_AddressToEntity = pattern("48 8B F9 48 83 C1 10 33 DB E8 ? ? ? ? 48 85 C0 75").count(1).get(0).get<int(int64_t)>(-21);
	if (m_AddressToEntity == nullptr) {
		LOG_ERROR("Unable to find addressToEntity");
	}

	m_pPedPool = FindPattern<five::fwBasePool *>("pedPool", "48 8B 05 ? ? ? ? 41 0F BF C8 0F BF 40 10", 3);
	m_pObjectPool = FindPattern<five::fwBasePool *>("objectPool", "48 8B 05 ? ? ? ? 8B 78 10 85 FF", 3);
	m_pPickupsPool = FindPattern<five::fwBasePool *>("pickupsPool", "4C 8B 05 ? ? ? ? 40 8A F2 8B E9", 3);
	m_pVehiclePool = FindPattern<five::sysMemPoolAllocator **>("vehiclePool", "48 8B 05 ? ? ? ? F3 0F 59 F6 48 8B 08", 3);
	// AddressToEntity computes the slot from the pool base and stride.
	m_pEntityPool = FindPattern<five::fwPool<five::fwScriptGuid> *>("entityPool", "4C 8B 05 ? ? ? ? 49 2B 00 49 63 48 14 48 99 48 F7 F9", 3);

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

// The initialiser loads the pool-name hash with `mov r8d, imm32` and later stores the new pool with `mov cs:global, rsi`.
static six::fwSlotPool ** FindSlotPoolByNameHash(uint32_t nameHash)
{
	char text[32];
	sprintf_s(text, "41 B8 %02X %02X %02X %02X", nameHash & 0xFF, (nameHash >> 8) & 0xFF, (nameHash >> 16) & 0xFF, nameHash >> 24);

	char * hashLoad = pattern(std::string(text)).count(1).get(0).get<char>(0);
	if (hashLoad == nullptr) {
		return nullptr;
	}

	for (char * p = hashLoad + 6; p < hashLoad + 0x100; p++) {
		if (p[0] == '\x48' && p[1] == '\x89' && p[2] == '\x35') {
			return reinterpret_cast<six::fwSlotPool **>(p + 7 + *reinterpret_cast<int32_t *>(p + 3));
		}
	}

	return nullptr;
}

bool SlotPools::Initialize()
{
	static const struct { EntityKind kind; uint32_t nameHash; const char * label; } NamedPools[] = {
		{ EntityKind::Vehicle,	0x23A26452, "vehicleSlotPool" },
		{ EntityKind::Ped,		0x69497B33, "pedSlotPool" },
		{ EntityKind::Object,	0xAF3469BC, "objectSlotPool" },
	};

	bool all = true;
	for (const auto & entry : NamedPools) {

		six::fwSlotPool ** global = FindSlotPoolByNameHash(entry.nameHash);
		m_pSlotPools[static_cast<int>(entry.kind)] = global;

		if (global == nullptr) {
			LOG_ERROR("%s not found (name hash 0x%08X)", entry.label, entry.nameHash);
			all = false;
			continue;
		}

		LOG_DEBUG("%s\t 0x%p", entry.label, global);
	}

	return all;
}

uint8_t * SlotPools::FindObject(int32_t handle) const
{
	EntityKind kind;
	switch (six::ScriptHandle::TypeCode(handle)) {
		case six::ScriptHandle::TypeVehicle:	kind = EntityKind::Vehicle; break;
		case six::ScriptHandle::TypePed:		kind = EntityKind::Ped; break;
		case six::ScriptHandle::TypeObject:	kind = EntityKind::Object; break;
		default:							return nullptr;
	}

	const six::fwSlotPool * pool = Get(kind);
	if (pool == nullptr) {
		return nullptr;
	}

	const uint32_t * const slotWordsEnd = pool->m_slotWords + pool->m_capacity;
	const size_t itemSize = pool->m_itemSize;
	uint8_t * object = pool->m_storage;

	for (const uint32_t * slotWord = pool->m_slotWords; slotWord != slotWordsEnd; slotWord++, object += itemSize) {

		if ((*slotWord & six::fwSlotPool::LiveSlot) == six::fwSlotPool::LiveSlot && *reinterpret_cast<const int32_t *>(object) == handle) {
			return object;
		}
	}

	return nullptr;
}

int SlotPools::CollectHandles(EntityKind kind, int * handles, int maxHandles) const
{
	static const uint32_t TypeCodes[] = { six::ScriptHandle::TypeVehicle, six::ScriptHandle::TypePed, six::ScriptHandle::TypeObject };

	const six::fwSlotPool * pool = Get(kind);
	if (pool == nullptr) {
		return 0;
	}

	const uint32_t typeCode = TypeCodes[static_cast<int>(kind)];
	const uint32_t * const slotWordsEnd = pool->m_slotWords + pool->m_capacity;
	const size_t itemSize = pool->m_itemSize;
	const uint8_t * object = pool->m_storage;

	int count = 0;
	for (const uint32_t * slotWord = pool->m_slotWords; slotWord != slotWordsEnd && count < maxHandles; slotWord++, object += itemSize) {

		if ((*slotWord & six::fwSlotPool::LiveSlot) != six::fwSlotPool::LiveSlot) {
			continue;
		}

		const int32_t handle = *reinterpret_cast<const int32_t *>(object);
		if (handle != 0 && six::ScriptHandle::TypeCode(handle) == typeCode) {
			handles[count++] = handle;
		}
	}

	return count;
}
