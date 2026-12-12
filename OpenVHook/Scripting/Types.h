#pragma once

template <typename T>
class fwPool
{
public:
	T *m_pData;
	uint8_t *m_bitMap;
	int32_t m_count;
	int32_t m_itemSize;
	int32_t m_unkItemIndex;
	int32_t m_freeSlotIndex;
	uint32_t m_flags;
private:
	char pad1[0x4];
public:

	bool full() const
	{
		return m_count - (m_flags & 0x3FFFFFFF) < 256;
	}

	bool isValid(int32_t index) const
	{
		return ~(m_bitMap[index] >> 7) & 1;
	}

	int32_t getHandle(int32_t index) const
	{
		return (index << 8) + m_bitMap[index];
	}

	T * get(int32_t index)
	{
		return m_pData + index * m_itemSize;
	}

	T ** begin() {
		return m_pData;
	}

	T ** end() {
		return (m_pData + m_count);
	}
};

class GenericPool
{
public:
	uint64_t m_poolStartAddress;
	uint8_t* m_byteArray;
	int32_t  m_count;
	int32_t  m_itemSize;
	int32_t  _unk1;
	double   _unk2;


	inline bool isValid(int i)
	{
		assert(i >= 0);
		return mask(i) != 0;
	}

	inline uint64_t getAddress(int i)
	{
		assert(i >= 0);
		return mask(i) & (m_poolStartAddress + i * m_itemSize);
	}

private:
	inline long long mask(int i)
	{
		long long num1 = m_byteArray[i] & 0x80; // check for high bit.
		return ~((num1 | -num1) >> 63);
	}
};

class VehiclePool
{
public:
	uint64_t *m_pData;		// off=0x00-0x08
	uint32_t m_size;				// off=0x08-0x0C
	char pad0[0x24];
	uint32_t* m_bitMap;			// off=0x30-0x38
	char pad1[0x28];
	int32_t m_count;			// off=0x60-0x64

	bool isValid(int32_t i) const
	{
		assert(i >= 0);
		return m_bitMap[i >> 5] >> (i & 0x1F) & 1;
	}

	uint64_t getAddress(int32_t i) const
	{
		return m_pData[i];
	}
};

struct EntityRef
{
	char pad[0x8];
	void * m_pEntity;
};

// Grand Theft Auto VI lock-free slot pool (constructed by rage::fwSlotPool::fwSlotPool);
// object = m_storage + index * m_itemSize.
// Large pools commit storage lazily in 64 KiB pages, so only live slots may be dereferenced.
struct SlotPool
{
	uint8_t *			m_storage;		// off=0x00
	uint32_t			m_itemSize;		// off=0x08
	uint32_t			m_capacity;		// off=0x0C
	volatile uint32_t	m_liveCount;	// off=0x10
	uint32_t			pad0;			// off=0x14
	uint16_t *			m_pageCommit;	// off=0x18, per-64 KiB commit counts; null when storage is fully committed
	volatile uint64_t	m_freeHead;		// off=0x20, low 32 bits index (0x1FFFE = empty), high 32 bits ABA tag
	uint32_t *			m_slotWords;	// off=0x28, low 17 bits next free index (0x1FFFF = live), high 15 bits generation
	uint32_t			m_liveMarker;	// off=0x30, 0x1FFFF, OR'd into a slot word on allocation

	static constexpr uint32_t LiveSlot = 0x1FFFF;

	bool IsLive(uint32_t index) const
	{
		return index < m_capacity && (m_slotWords[index] & LiveSlot) == LiveSlot;
	}

	uint8_t * GetAt(uint32_t index) const
	{
		return IsLive(index) ? m_storage + static_cast<uint64_t>(index) * m_itemSize : nullptr;
	}
};

// Grand Theft Auto VI script handle: (epoch << 22) + (typeCode << 17) + serial. Registered objects store their handle
// at +0x0.
namespace ScriptHandleGTA
{
	inline uint32_t Serial(int32_t handle) { return static_cast<uint32_t>(handle) & 0xFFFF; }
	inline uint32_t TypeCode(int32_t handle) { return (static_cast<uint32_t>(handle) >> 17) & 0x1F; }
	inline uint32_t Epoch(int32_t handle) { return static_cast<uint32_t>(handle) >> 22; }

	// Type code 4 covers props, pickups and other generic script entities.
	enum : uint32_t
	{
		TypeVehicle = 2,
		TypePed = 3,
		TypeObject = 4,
	};
}
