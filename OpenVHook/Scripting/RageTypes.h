#pragma once

#include "..\OpenVHook.h"

#include <assert.h>

// RAGE structures mirrored from the game, one namespace per engine version; both are compiled in because the engine
// version is chosen at run time. A type the engine is known to name keeps that name and its casing; the rest are
// named for what they hold.

// Grand Theft Auto V.
namespace rage::five {

	class scrThread {
	public:

		enum State {
			RUNNING,
			BLOCKED,
			ABORTED,
		};

		enum Priority {
			THREAD_PRIO_NORMAL = 1,
		};

		struct Serialized {

			uint32_t					m_ThreadId; 		//0x0000
			uint32_t					m_Prog; 			//0x0004
			State						m_State; 			//0x0008
			int32_t						m_PC; 				//0x000C
			int32_t						m_FP; 				//0x0010
			int32_t						m_SP; 				//0x0014
			float						m_TimerA; 			//0x0018
			float						m_TimerB; 			//0x001C
			float						m_Wait; 			//0x0020
			int32_t						m_MinPC; 			//0x0024
			int32_t						m_MaxPC;			//0x0028
			char _0x002C[52];
			Priority					m_Priority;			//0x0060
			char _0x0064[68];
		};

		// Legacy 3889 collects one 0x24-byte record per thread, including empty slots.
		struct Snapshot {
			uint32_t threadId;
			uint32_t programId;
			uint32_t value;
			uint8_t additionalData[0x15];
			uint8_t active;
		};
		static_assert( sizeof( Snapshot ) == 0x24 && offsetof( Snapshot, active ) == 0x21 );

		// What a native handler is called with.
		struct Info {
		protected:

			void *		ResultPtr;
			uint32_t	ParamCount;
			void *		Params;

			uint32_t	BufferCount;
			void *		Orig[4];
			float		Buffer[4][4];
			char _0x0080[96];

		public:

			template<typename T>
			inline T GetArgument( int idx ) {

				intptr_t * arguments = (intptr_t*)Params;
				return *(T*)&arguments[idx];
			}

			template<typename T>
			inline void SetResult( int idx, T value ) {

				intptr_t * returnValues = (intptr_t*)ResultPtr;
				*(T*)&returnValues[idx] = value;
			}

			inline int GetArgumentCount() {

				return ParamCount;
			}

			inline void * GetArgumentPointer() {

				return Params;
			}

			inline void * GetResultPointer() {

				return ResultPtr;
			}

			template<typename T>
			inline T GetResult( int idx ) {

				intptr_t * returnValues = (intptr_t*)ResultPtr;
				return *(T*)&returnValues[idx];
			}
		};

	protected:

		Serialized					m_Serialized;		//0x0008
		__int64						m_Stack;			//0x00B0
		int32_t						m_iInstructionCount;	//0x00B8
		int32_t						m_argStructSize;	//0x00BC
		int32_t						m_argStructOffset;	//0x00C0
		uint32_t					m_snapshotValue{};	//0x00C4
		const char *				m_AbortReason;		//0x00C8

	public:

		virtual ~scrThread() {}
		virtual void				Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) = 0;
		virtual State				Run( uint32_t opsToExecute ) = 0;
		virtual State				Update( uint32_t opsToExecute ) = 0;
		virtual void				Kill() = 0;

		// The game calls vtable slot +0x28 independently of Run. OVH has no extra counters to report.
		virtual void WriteSnapshot( Snapshot & out ) const {

			out = {};
			out.threadId = m_Serialized.m_ThreadId;
			out.programId = m_Serialized.m_Prog;
			out.value = m_snapshotValue;
			out.active = out.threadId != 0 || out.programId != 0;
		}

		inline Serialized *			GetSerialized() { return &m_Serialized; }
		inline uint32_t				GetId() { return m_Serialized.m_ThreadId; }
	};

	template<typename T>
	class atArray {
	private:

		T *			m_Elements;
		uint16_t	m_Count;
		uint16_t	m_Capacity;

	public:

		T * begin() {

			return m_Elements;
		}

		T * end() {

			return ( m_Elements + m_Count );
		}

		T & operator[]( uint16_t index ) {

			return m_Elements[index];
		}

		bool IsPopulated() const volatile {

			return m_Count != 0 && m_Elements != nullptr;
		}

		uint16_t GetCount() const {

			return m_Count;
		}
	};

	typedef void( __cdecl * NativeHandlerFunction )( scrThread::Info * context );

	enum GameState {
		GameStatePlaying,
		GameStateIntro,
		GameStateLicense = 3,
		GameStateMainMenu = 5,
		GameStateLoadingSP_MP = 6
	};

	class scriptHandlerMgr {
	public:

		virtual ~scriptHandlerMgr();
		virtual void Init() = 0;
		virtual void Update() = 0;
		virtual void Shutdown() = 0;
		virtual void NetworkInit() = 0;
		virtual void NetworkUpdate() = 0;
		virtual void NetworkShutdown() = 0;
		virtual void * GetScriptId( const scrThread * thread ) = 0;
		virtual void * CreateScriptHandler( scrThread * thread ) = 0;
		virtual void * GetScriptHandler( const void * scriptId ) = 0;
		virtual void RegisterScript( scrThread * thread ) = 0;
	};

#pragma pack(push, 4)
	// The low byte of a native hash selects one of 256 chains.
	struct scrCommandHash {

		struct PlainBucket {
			PlainBucket *				next;
			NativeHandlerFunction		handlers[7];
			uint32_t					count;
			uint32_t					padding;
			uint64_t					hashes[7];

			const PlainBucket * Next() const { return next; }
			uint32_t Count() const { return count; }
			uint64_t Hash( uint32_t index ) const { return hashes[index]; }
		};

		// Lookup prefix only. The registration writer allocates additional data.
		struct EncodedBucket {
			struct HashEntry {
				uint32_t				reserved;
				uint64_t				value;
				uint32_t				key;
			};

			uint64_t					next;
			uint64_t					nextKey;
			NativeHandlerFunction		handlers[7];
			uint32_t					count;
			uint32_t					countKey;
			HashEntry					hashes[7];

			const EncodedBucket * Next() const;
			uint32_t Count() const;
			uint64_t Hash( uint32_t index ) const;
		};

		const void * buckets[256];
	};
#pragma pack(pop)

	class fwBasePool
	{
	public:
		uint8_t* m_aStorage;
		uint8_t* m_aFlags;
		int32_t  m_nSize;
		int32_t  m_nStorageSize;
		int32_t  m_nFirstFreeIndex;
		int32_t  m_nLastFreeIndex;
		int32_t  m_numSlotsUsed : 30;
		int32_t  m_bOwnsArrays : 2;

		inline int32_t GetSize() const
		{
			return m_nSize;
		}

		inline bool IsValid(int i)
		{
			assert(i >= 0);
			return Mask(i) != 0;
		}

		inline uint64_t GetAddress(int i)
		{
			assert(i >= 0);
			return Mask(i) & (reinterpret_cast<uint64_t>(m_aStorage) + i * m_nStorageSize);
		}

	private:
		inline long long Mask(int i)
		{
			long long num1 = m_aFlags[i] & 0x80; // check for high bit.
			return ~((num1 | -num1) >> 63);
		}
	};

	template <typename T>
	class fwPool : public fwBasePool
	{
	public:
		T * GetSlot(int32_t index) const
		{
			return reinterpret_cast<T *>(m_aStorage) + index;
		}
	};

	// The allocator behind CVehicle's pool. Its members are the engine's nested ones flattened: m_pData, m_size and
	// m_bitMap belong to its m_pool, m_count is the used-entry count of its m_poolHashTable.
	class sysMemPoolAllocator
	{
	public:
		uint64_t *m_pData;		// off=0x00-0x08
		uint32_t m_size;				// off=0x08-0x0C
		char pad0[0x24];
		uint32_t* m_bitMap;			// off=0x30-0x38
		char pad1[0x28];
		int32_t m_count;			// off=0x60-0x64

		int32_t GetSize() const
		{
			return m_count;
		}

		bool IsValid(int32_t i) const
		{
			assert(i >= 0);
			return m_bitMap[i >> 5] >> (i & 0x1F) & 1;
		}

		uint64_t GetAddress(int32_t i) const
		{
			return m_pData[i];
		}
	};

	struct fwScriptGuid
	{
		char pad[0x8];
		void * m_pBase;
	};
}

// Grand Theft Auto VI.
namespace rage::six {

	// Managed VI script. The engine recycles these objects and assigns a fresh id at each start.
	struct scrThread
	{
		uint8_t		pad0[0x270];
		void *		program;
		uint8_t		pad278[0x68];
		uint32_t	entryKind;
		uint32_t	pad2E4;
		uint64_t	entry;
		uint8_t		pad2F0[0x54];
		uint8_t		state;
		uint8_t		pad345[3];
		uint32_t	id;
	};
	static_assert( offsetof( scrThread, id ) == 0x348 );

	struct ScriptPool
	{
		scrThread ** slots;
		uint16_t	count;
		uint8_t		padA[6];
		uint16_t	capacity;
	};

	struct ScriptStart
	{
		uint32_t	kind;
		uint32_t	pad;
		uint64_t	entry;
		void *		args;
		uint64_t	argCount;
	};
	static_assert( sizeof( ScriptStart ) == 0x20 );

	// The active thread is reached through a holder object at the TLS offset.
	struct ActiveThreadHolder
	{
		void *		pad0;
		scrThread *	activeThread;
	};

	// Names a script function to the engine's script function call: a code offset into a program, or a native when
	// the top bit of the offset is set. A program keeps the hash of its name at +0x10.
	struct ScriptFunctionRef
	{
		uint32_t	offset;
		uint32_t	pad;
		void *		program;
	};

	// What a native handler is called with; results go after the arguments.
	struct NativeFrame
	{
		uint64_t *	args;
		uint64_t *	results;
		uint32_t	argCount;
		uint32_t	resultCount;
	};

	static_assert( sizeof( NativeFrame ) == 0x18 && offsetof( NativeFrame, argCount ) == 0x10 && offsetof( NativeFrame, resultCount ) == 0x14 );

	typedef void( *NativeHandlerFunction )( NativeFrame * frame );

	// What the title's natives take and return for an entity: two argument slots the engine maps to its object.
	struct EntityReference
	{
		uint64_t	lo;
		uint64_t	hi;
	};

	static_assert( sizeof( EntityReference ) == 0x10 );

	// Lock-free slot pool; object = m_storage + index * m_itemSize. Large pools commit storage lazily in 64 KiB pages,
	// so only live slots may be dereferenced.
	struct fwSlotPool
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

	// Script handle: (epoch << 22) + (typeCode << 17) + serial. Registered objects store their handle at +0x0.
	namespace ScriptHandle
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
}
