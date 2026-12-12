/*
	THIS FILE IS A PART OF GTA V SCRIPT HOOK SDK
				http://dev-c.com			
			(C) Alexander Blade 2015
*/

#pragma once

#include "main.h"

#include <string.h>

#ifdef OPENVHOOK_GTA_VI

#include "types.h"

template <typename T>
static inline void nativePush(T val)
{
	static_assert(sizeof(T) <= sizeof(UINT64) || sizeof(T) == 2 * sizeof(UINT64), "a native argument is one or two 8-byte slots");
	UINT64 slots[2] = {};
	memcpy(slots, &val, sizeof(T));
	nativePush64(slots[0]);
	if (sizeof(T) > sizeof(UINT64))
	{
		nativePush64(slots[1]);
	}
}

// A struct argument: its fields lie on 4-byte boundaries, a vector on a 16-byte one, and it fills whole slots.
template <size_t Slots>
struct NativeStruct
{
	UINT64 slots[Slots];
};

template <typename T>
struct NativeStructField
{
	static_assert(sizeof(T) == 4, "a struct field is a 4-byte value, a ScrGuid or a Vector3");
	static constexpr size_t offset(size_t end) { return (end + 3) & ~static_cast<size_t>(3); }
};

template <>
struct NativeStructField<ScrGuid>
{
	static constexpr size_t offset(size_t end) { return (end + 3) & ~static_cast<size_t>(3); }
};

template <>
struct NativeStructField<Vector3>
{
	static constexpr size_t offset(size_t end) { return (end + 15) & ~static_cast<size_t>(15); }
};

template <typename... T>
struct NativeStructSize;

template <>
struct NativeStructSize<>
{
	static constexpr size_t from(size_t end) { return end; }
};

template <typename T, typename... Rest>
struct NativeStructSize<T, Rest...>
{
	static constexpr size_t from(size_t end) { return NativeStructSize<Rest...>::from(NativeStructField<T>::offset(end) + sizeof(T)); }
};

static inline void nativeStructWrite(unsigned char *, size_t)
{
}

template <typename T, typename... Rest>
static inline void nativeStructWrite(unsigned char *bytes, size_t end, const T &field, const Rest &... rest)
{
	const size_t offset = NativeStructField<T>::offset(end);
	memcpy(bytes + offset, &field, sizeof(T));
	nativeStructWrite(bytes, offset + sizeof(T), rest...);
}

template <typename... T>
static inline NativeStruct<(NativeStructSize<T...>::from(0) + 7) / 8> nativeStruct(T... fields)
{
	NativeStruct<(NativeStructSize<T...>::from(0) + 7) / 8> packed = {};
	nativeStructWrite(reinterpret_cast<unsigned char *>(packed.slots), 0, fields...);
	return packed;
}

template <size_t Slots>
static inline void nativePush(NativeStruct<Slots> val)
{
	for (size_t i = 0; i < Slots; i++)
	{
		nativePush64(val.slots[i]);
	}
}

#else

template <typename T>
static inline void nativePush(T val)
{
	UINT64 val64 = 0;
	if (sizeof(T) > sizeof(UINT64))
	{
		throw "error, value size > 64 bit";
	}
	*reinterpret_cast<T *>(&val64) = val; // &val + sizeof(dw) - sizeof(val)
	nativePush64(val64);
}

#endif

template <typename R>
static inline R invoke(UINT64 hash)
{
	nativeInit(hash);
	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1>
static inline R invoke(UINT64 hash, T1 P1)
{
	nativeInit(hash);

	nativePush(P1);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2>
static inline R invoke(UINT64 hash, T1 P1, T2 P2)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19, typename T20>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19, T20 P20)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);
	nativePush(P20);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19, typename T20, typename T21>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19, T20 P20, T21 P21)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);
	nativePush(P20);
	nativePush(P21);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19, typename T20, typename T21, typename T22>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19, T20 P20, T21 P21, T22 P22)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);
	nativePush(P20);
	nativePush(P21);
	nativePush(P22);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19, typename T20, typename T21, typename T22, typename T23>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19, T20 P20, T21 P21, T22 P22, T23 P23)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);
	nativePush(P20);
	nativePush(P21);
	nativePush(P22);
	nativePush(P23);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19, typename T20, typename T21, typename T22, typename T23, typename T24>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19, T20 P20, T21 P21, T22 P22, T23 P23, T24 P24)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);
	nativePush(P20);
	nativePush(P21);
	nativePush(P22);
	nativePush(P23);
	nativePush(P24);

	return *reinterpret_cast<R *>(nativeCall());
}

template <typename R, typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7, typename T8, typename T9, typename T10, typename T11, typename T12, typename T13, typename T14, typename T15, typename T16, typename T17, typename T18, typename T19, typename T20, typename T21, typename T22, typename T23, typename T24, typename T25>
static inline R invoke(UINT64 hash, T1 P1, T2 P2, T3 P3, T4 P4, T5 P5, T6 P6, T7 P7, T8 P8, T9 P9, T10 P10, T11 P11, T12 P12, T13 P13, T14 P14, T15 P15, T16 P16, T17 P17, T18 P18, T19 P19, T20 P20, T21 P21, T22 P22, T23 P23, T24 P24, T25 P25)
{
	nativeInit(hash);

	nativePush(P1);
	nativePush(P2);
	nativePush(P3);
	nativePush(P4);
	nativePush(P5);
	nativePush(P6);
	nativePush(P7);
	nativePush(P8);
	nativePush(P9);
	nativePush(P10);
	nativePush(P11);
	nativePush(P12);
	nativePush(P13);
	nativePush(P14);
	nativePush(P15);
	nativePush(P16);
	nativePush(P17);
	nativePush(P18);
	nativePush(P19);
	nativePush(P20);
	nativePush(P21);
	nativePush(P22);
	nativePush(P23);
	nativePush(P24);
	nativePush(P25);

	return *reinterpret_cast<R *>(nativeCall());
}