#include "Pools.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\Log.h"

using namespace Utility;

bool EntityPools::Initialize()
{
	LOG_PRINT("Initializing Pools...");

	m_AddressToEntity = pattern("48 89 5c 24 ? 48 89 74 24 ? 57 48 83 ec 20 8b 15 ? ? ? ? 48 8b f9 48 83 c1 10 33 db").count(1).get(0).get<int(int64_t)>();
	if (m_AddressToEntity == nullptr) {
		LOG_ERROR("Unable to find addressToEntity");
	}

	m_pPedPool = LocateOperand<GenericPool *>("pedPool", "48 8B 05 ? ? ? ? 41 0F BF C8 0F BF 40 10", 3);
	m_pObjectPool = LocateOperand<GenericPool *>("objectPool", "48 8B 05 ? ? ? ? 8B 78 10 85 FF", 3);
	m_pPickupsPool = LocateOperand<GenericPool *>("pickupsPool", "4C 8B 05 ? ? ? ? 40 8A F2 8B E9", 3);
	m_pVehiclePool = LocateOperand<VehiclePool **>("vehiclePool", "48 8B 05 ? ? ? ? F3 0F 59 F6 48 8B 08", 3);
	m_pEntityPool = LocateOperand<fwPool<EntityRef> *>("entityPool", "4C 8B 0D ? ? ? ? 44 8B C1 49 8B 41 08", 3);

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

	const fwPool<EntityRef> * entityPool = *m_pEntityPool;
	const int index = handle >> 8;

	if (index >= 0 && index < entityPool->m_count && entityPool->m_bitMap[index] == (handle & 0xFF)) {
		return static_cast<uint8_t *>(entityPool->m_pData[index].m_pEntity);
	}

	return nullptr;
}

template<typename Pool>
int EntityPools::Collect(Pool * pool, int * handles, int maxHandles) const
{
	const int slots = pool->m_count;

	int count = 0;
	for (int i = 0; i < slots && count < maxHandles; i++) {

		if (uint64_t address = pool->getAddress(i)) {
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
static SlotPool ** FindSlotPoolByNameHash(uint32_t nameHash)
{
	char text[32];
	sprintf_s(text, "41 B8 %02X %02X %02X %02X", nameHash & 0xFF, (nameHash >> 8) & 0xFF, (nameHash >> 16) & 0xFF, nameHash >> 24);

	char * hashLoad = pattern(std::string(text)).count(1).get(0).get<char>(0);
	if (hashLoad == nullptr) {
		return nullptr;
	}

	for (char * p = hashLoad + 6; p < hashLoad + 0x100; p++) {
		if (p[0] == '\x48' && p[1] == '\x89' && p[2] == '\x35') {
			return reinterpret_cast<SlotPool **>(p + 7 + *reinterpret_cast<int32_t *>(p + 3));
		}
	}

	return nullptr;
}

bool SlotPools::Initialize()
{
	static const struct { EntityKind kind; uint32_t nameHash; const char * label; } kPools[] = {
		{ EntityKind::Vehicle,	0x23A26452, "vehicleSlotPool" },
		{ EntityKind::Ped,		0x69497B33, "pedSlotPool" },
		{ EntityKind::Object,	0xAF3469BC, "objectSlotPool" },
	};

	bool all = true;
	for (const auto & entry : kPools) {

		SlotPool ** global = FindSlotPoolByNameHash(entry.nameHash);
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
	switch (ScriptHandleGTA::TypeCode(handle)) {
		case ScriptHandleGTA::TypeVehicle:	kind = EntityKind::Vehicle; break;
		case ScriptHandleGTA::TypePed:		kind = EntityKind::Ped; break;
		case ScriptHandleGTA::TypeObject:	kind = EntityKind::Object; break;
		default:							return nullptr;
	}

	const SlotPool * pool = Get(kind);
	if (pool == nullptr) {
		return nullptr;
	}

	const uint32_t * const slotWordsEnd = pool->m_slotWords + pool->m_capacity;
	const size_t itemSize = pool->m_itemSize;
	uint8_t * object = pool->m_storage;

	for (const uint32_t * slotWord = pool->m_slotWords; slotWord != slotWordsEnd; slotWord++, object += itemSize) {

		if ((*slotWord & SlotPool::LiveSlot) == SlotPool::LiveSlot && *reinterpret_cast<const int32_t *>(object) == handle) {
			return object;
		}
	}

	return nullptr;
}

int SlotPools::CollectHandles(EntityKind kind, int * handles, int maxHandles) const
{
	static const uint32_t typeCodes[] = { ScriptHandleGTA::TypeVehicle, ScriptHandleGTA::TypePed, ScriptHandleGTA::TypeObject };

	const SlotPool * pool = Get(kind);
	if (pool == nullptr) {
		return 0;
	}

	const uint32_t typeCode = typeCodes[static_cast<int>(kind)];
	const uint32_t * const slotWordsEnd = pool->m_slotWords + pool->m_capacity;
	const size_t itemSize = pool->m_itemSize;
	const uint8_t * object = pool->m_storage;

	int count = 0;
	for (const uint32_t * slotWord = pool->m_slotWords; slotWord != slotWordsEnd && count < maxHandles; slotWord++, object += itemSize) {

		if ((*slotWord & SlotPool::LiveSlot) != SlotPool::LiveSlot) {
			continue;
		}

		const int32_t handle = *reinterpret_cast<const int32_t *>(object);
		if (handle != 0 && ScriptHandleGTA::TypeCode(handle) == typeCode) {
			handles[count++] = handle;
		}
	}

	return count;
}
