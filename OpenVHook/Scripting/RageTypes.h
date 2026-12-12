#pragma once

#include "..\OpenVHook.h"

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
		const char *				m_AbortReason;		//0x00C8

	public:

		virtual ~scrThread() {}
		virtual void				Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) = 0;
		virtual State				Run( uint32_t opsToExecute ) = 0;
		virtual State				Update( uint32_t opsToExecute ) = 0;
		virtual void				Kill() = 0;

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

		int16_t GetCount() {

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

#pragma pack(push)
#pragma pack(4)		// _unknown 4 bytes
	// The engine's native table; a hash selects one of 256 chains of buckets.
	template<typename T>
	struct scrCommandHash {

		// https://www.unknowncheats.me/forum/grand-theft-auto-v/144028-reversal-thread-81.html#post1931323
		struct Bucket {
			uint64_t nextRegBase;
			uint64_t nextRegKey;
			T handlers[7];
			uint32_t numEntries1;
			uint32_t numEntries2;
			uint32_t _unknown;
			uint64_t hashes[7];

			/*
				// decryption
				key = this ^ nextRegKey  // only lower 32 bits
				nextReg = nextRegBase ^ key<<32 ^ key

				// encryption
				key = this ^ nextRegKey  // only lower 32 bits
				nextRegBase = nextReg ^ key<<32 ^ key

				only lower 32 bits of this^nextRegKey are used, higher 32 bits are ignored.
				thus, higher 32 bit of nexRegBase must contain the info of (masked) higher address of next registration.
				the first two members of struct are named as Base/Key respectively in that sense.
			*/
			inline Bucket* GetNextRegistration() {
				uint32_t key = static_cast<uint32_t>(reinterpret_cast<uint64_t>(this) ^ nextRegKey);
				return reinterpret_cast<Bucket*>(nextRegBase ^ (static_cast<uint64_t>(key) << 32) ^ key);
			}

			inline void SetNextRegistration(Bucket* nextReg, uint64_t nextKey) {
				nextRegKey = nextKey;
				uint32_t key = static_cast<uint32_t>(reinterpret_cast<uint64_t>(this) ^ nextRegKey);
				nextRegBase = reinterpret_cast<uint64_t>(nextReg) ^ (static_cast<uint64_t>(key) << 32) ^ key;
			}

			inline uint32_t GetNumEntries() {
				return static_cast<uint32_t>(reinterpret_cast<uint64_t>(&numEntries1)) ^ numEntries1 ^ numEntries2;
			}

			inline uint64_t GetHash(uint32_t index) {
				uint32_t key = static_cast<uint32_t>(reinterpret_cast<uint64_t>(&hashes[2 * index]) ^ hashes[2 * index + 1]);
				return hashes[2 * index] ^ (static_cast<uint64_t>(key) << 32) ^ key;
			}
		};

		Bucket * m_Buckets[256];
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

	// A thread whose state is 7 has been killed; one with a program context is running a script.
	struct scrThread
	{
		uint8_t		pad0[0x344];
		uint8_t		state;
		uint8_t		pad345[3];
		uint32_t	id;
		uint8_t		pad34C[0x2C];
		void *		programContext;
	};

	// Script threads are kept in an open-addressed table of 16-byte entries, looked up by thread id.
	struct ThreadTableEntry
	{
		uint32_t	threadId;
		uint32_t	pad;
		scrThread *	thread;
	};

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
		void *		args;
		void *		results;
		uint32_t	argCount;
		uint32_t	resultCount;
	};

	typedef void( *NativeHandlerFunction )( NativeFrame * frame );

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
