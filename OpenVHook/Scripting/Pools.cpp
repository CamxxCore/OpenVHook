#include "Pools.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\Log.h"

using namespace Utility;

bool CPools::Initialize()
{
	LOG_PRINT("Initializing Pools...");

	executable_meta executable;
	executable.EnsureInit();

	auto addressToEntityPattern = pattern("48 89 5c 24 ? 48 89 74 24 ? 57 48 83 ec 20 8b 15 ? ? ? ? 48 8b f9 48 83 c1 10 33 db");
	
	char* location = addressToEntityPattern.count(1).get(0).get<char>(0);
	if (location == nullptr) {

		LOG_ERROR("Unable to find addressToEntityPattern");
		return false;
	}

	m_AddressToEntity = reinterpret_cast<decltype(m_AddressToEntity)>(location);
	LOG_DEBUG("addressToEntity\t 0x%p (0x%.8X)", m_AddressToEntity, reinterpret_cast<uintptr_t>(m_AddressToEntity) - executable.begin());

	auto pedPoolPattern = pattern("48 8B 05 ? ? ? ? 41 0F BF C8 0F BF 40 10"); 

	location = pedPoolPattern.count(1).get(0).get<char>(3);
	if (location == nullptr) {

		LOG_ERROR("Unable to find pedPoolPattern");
		return false;
	}
	m_pPedPool = reinterpret_cast<decltype(m_pPedPool)>(location + *(int32_t*)location + 4);
	LOG_DEBUG("pedPool\t 0x%p (0x%.8X)", m_pPedPool, reinterpret_cast<uintptr_t>(m_pPedPool) - executable.begin());

	auto objectPoolPattern = pattern("48 8B 05 ? ? ? ? 8B 78 10 85 FF"); 

	location = objectPoolPattern.count(1).get(0).get<char>(3);
	if (location == nullptr) {

		LOG_ERROR("Unable to find objectPoolPattern");
		return false;
	}
	m_pObjectPool = reinterpret_cast<decltype(m_pObjectPool)>(location + *(int32_t*)location + 4);
	LOG_DEBUG("objectPool\t 0x%p (0x%.8X)", m_pObjectPool, reinterpret_cast<uintptr_t>(m_pObjectPool) - executable.begin());

	auto pickupPoolPattern = pattern("4C 8B 05 ? ? ? ? 40 8A F2 8B E9");  

	location = pickupPoolPattern.count(1).get(0).get<char>(3);
	if (location == nullptr) {

		LOG_ERROR("Unable to find pickupsPoolPattern");
		return false;
	}
	m_pPickupsPool = reinterpret_cast<decltype(m_pPickupsPool)>(location + *(int32_t*)location + 4);
	LOG_DEBUG("pickupsPool\t 0x%p (0x%.8X)", m_pPickupsPool, reinterpret_cast<uintptr_t>(m_pPickupsPool) - executable.begin());

	auto vehiclePoolPattern = pattern("48 8B 05 ? ? ? ? F3 0F 59 F6 48 8B 08"); 

	location = vehiclePoolPattern.count(1).get(0).get<char>(3);
	if (location == nullptr) {

		LOG_ERROR("Unable to find vehiclePoolPattern");
		return false;
	}
	m_pVehiclePool = reinterpret_cast<decltype(m_pVehiclePool)>(location + *(int32_t*)location + 4);
	LOG_DEBUG("vehiclePool\t 0x%p (0x%.8X)", m_pVehiclePool, reinterpret_cast<uintptr_t>(m_pVehiclePool) - executable.begin());

	auto entityPoolPattern = pattern("4C 8B 0D ? ? ? ? 44 8B C1 49 8B 41 08");  

	location = entityPoolPattern.count(1).get(0).get<char>(3);
	if (location == nullptr) {

		LOG_ERROR("Unable to find entityPoolPattern");
		return false;
	}
	m_pEntityPool = reinterpret_cast<decltype(m_pEntityPool)>(location + *(int32_t*)location + 4);
	LOG_DEBUG("entityPool\t 0x%p (0x%.8X)", m_pEntityPool, reinterpret_cast<uintptr_t>(m_pEntityPool) - executable.begin());

	LOG_PRINT("Pool Init Finished");

	return true;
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

bool CPools::InitializeSlotPools()
{
	static const struct { SlotPoolId id; uint32_t nameHash; const char * label; } kPools[] = {
		{ SlotPoolId::Vehicles,	0x23A26452, "vehicleSlotPool" },
		{ SlotPoolId::Peds,		0x69497B33, "pedSlotPool" },
		{ SlotPoolId::Objects,	0xAF3469BC, "objectSlotPool" },
	};

	executable_meta executable;
	executable.EnsureInit();

	bool all = true;
	for (const auto & entry : kPools) {

		SlotPool ** global = FindSlotPoolByNameHash(entry.nameHash);
		m_pSlotPools[static_cast<int>(entry.id)] = global;

		if (global == nullptr) {
			LOG_ERROR("%s not found (name hash 0x%08X)", entry.label, entry.nameHash);
			all = false;
			continue;
		}

		LOG_DEBUG("%s\t 0x%p (0x%.8X)", entry.label, global, reinterpret_cast<uintptr_t>(global) - executable.begin());
	}

	return all;
}

uint8_t * CPools::FindSlotPoolObject(int32_t handle) const
{
	SlotPoolId id;
	switch (ScriptHandleGTA::TypeCode(handle)) {
		case ScriptHandleGTA::TypeVehicle:	id = SlotPoolId::Vehicles; break;
		case ScriptHandleGTA::TypePed:		id = SlotPoolId::Peds; break;
		case ScriptHandleGTA::TypeObject:		id = SlotPoolId::Objects; break;
		default:								return nullptr;
	}

	const SlotPool * pool = GetSlotPool(id);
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

int CPools::CollectSlotPoolHandles(SlotPoolId id, uint32_t typeCode, int * handles, int maxHandles) const
{
	const SlotPool * pool = GetSlotPool(id);
	if (pool == nullptr) {
		return 0;
	}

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
