#pragma once
#include <Windows.h>
#include <cstdint>
#include <string>

#include "Enum.h"

/* MACRO FOR MEMORY PADDING - HELPS AVOID DECLARING UNUSED PROPERTY CLASSES/STRUCTURES */
#define CONCAT_IMPL(x, y) x##y
#define MACRO_CONCAT(x, y) CONCAT_IMPL(x, y)
#define PAD(SIZE) unsigned char MACRO_CONCAT(_pad, __COUNTER__)[SIZE];

#define GOBJECTS_OFFSET		0x438C890
#define GNAMES_OFFSET		0x43D4790

bool InitializeSDK(uintptr_t GObjects = GOBJECTS_OFFSET, uintptr_t GNames = GNAMES_OFFSET);

class FUObjectItem
{
public:
	class UObject*	Object;			// 0x0000(0x0008)
	int32_t			SerialNumber;	// 0x0008(0x0004)
	int32_t			Flags;			// 0x000C(0x0004)
};

class FChunkedFixedUObjectArray
{
public:
	class FUObjectItem**				Objects;				// 0x0000(0x0008)
	class FUObjectItem*					PreAllocatedObjects;	// 0x0008(0x0008)
	int32_t								MaxElements;			// 0x0010(0x0004)
	int32_t								NumElements;			// 0x0014(0x0004)
	int32_t								MaxChunks;				// 0x0018(0x0004)
	int32_t								NumChunks;				// 0x001C(0x0004)

	static const constexpr int32_t		NumElementsPerChunk = 64 * 1024;

	static inline int32_t(*pAllocateSerialNumber)(class FChunkedFixedUObjectArray* Objects, int32_t Index) = nullptr;

	bool IsValidIndex(int32_t Index) const
	{
		return Index < Count() && Index >= 0;
	}

	int32_t AllocateSerialNumber(int32_t Index);

	int32_t Count() const;

	int32_t Max() const;

	class FUObjectItem* GetObjectPtr(int32_t Index) const;

	class UObject* GetByIndex(int32_t index) const;

	class FUObjectItem* GetItemByIndex(int32_t index) const
	{
		class FUObjectItem* ItemPtr = GetObjectPtr(index);
		if (!ItemPtr) 
			return nullptr;
		return ItemPtr;
	}

	class UObject* operator[](int32_t i)
	{
		return GetByIndex(i);
	}

	const class UObject* operator[](int32_t i) const
	{
		return GetByIndex(i);
	}
};

class FNameEntry
{
private:
	int32_t			Index;    // 0x0000(0x0004)
	PAD(0x4);
	FNameEntry*		HashNext; // 0x0008(0x0008)
	union
	{
		char AnsiName[1024];
		wchar_t WideName[1024];
	};

public:
	const int32_t GetIndex() const
	{
		return Index >> 0x1;
	}

	bool IsWide() const
	{
		return Index & 0x1;
	}

	std::string GetAnsiName() const
	{
		return std::string(AnsiName);
	}

	std::wstring GetWideName() const
	{
		return std::wstring(WideName);
	}

	std::string GetName() const
	{
		return GetAnsiName();
	}
};

template<typename ElementType, int32_t ElementsPerChunk>
class TStaticIndirectArrayThreadSafeRead
{
public:
	ElementType**		Chunks[128]; // 0x0000(0x0400)
	uint32_t			NumElements; // 0x0400(0x0004)
	uint32_t			NumChunks;   // 0x0404(0x0004)

	ElementType* GetItemPtr(int32_t index) const
	{
		int32_t ChunkIndex = index / ElementsPerChunk;
		int32_t WithinChunkIndex = index % ElementsPerChunk;
		ElementType* Chunk = (*Chunks)[ChunkIndex];
		int offset = WithinChunkIndex * 0x8;
		uintptr_t ptrAddress = *reinterpret_cast<uintptr_t*>(reinterpret_cast<uint8_t*>(Chunk) + offset);
		ElementType* ItemPtr = reinterpret_cast<ElementType*>(ptrAddress);
		return ItemPtr;
	}

	int32_t Count()
	{
		return 238300;
	}

	ElementType* operator[](int32_t index) const
	{
		try
		{
			ElementType* ItemPtr = GetItemPtr(index);
			return ItemPtr ? ItemPtr : nullptr;
		}
		catch (...)
		{
			return nullptr;
		}
	}
};

class TNameEntryArray : public TStaticIndirectArrayThreadSafeRead<FNameEntry, 16384> {};

class FName
{
public:
	int32_t		ComparisonIndex; // 0x0000(0x0004)
	uint32_t	Number;		 // 0x0004(0x0004)

	static inline class TNameEntryArray* GNames = nullptr;

	FName();

	FName(int32_t i);

	FName(const char* nameToFind);

	FName(const wchar_t* nameToFind);

	static class TNameEntryArray& GetGlobalNames();

	std::string GetNameA() const;

	std::wstring GetNameW() const;

	std::string GetName() const;
};

class UClass;
class UObject
{
public:
	void*			VfTable;		// 0x0000(0x0008)
	int32_t			Flags;			// 0x0008(0x0004)
	int				InternalIndex;	// 0x000C(0x0004)
	class UClass*	Class;			// 0x0010(0x0008)
	class FName		Name;			// 0x0018(0x0008)
	class UObject*	Outer;			// 0x0020(0x0008)

	static inline FChunkedFixedUObjectArray* GObjects = nullptr;

	static FChunkedFixedUObjectArray& GetGlobalObjects();

	std::string GetName() const;

	std::string GetFullName() const;

	template<typename T>
	static T* FindObject(const std::string& name)
	{
		for (int32_t i = 0; i < UObject::GetGlobalObjects().Count(); ++i)
		{
			auto object = UObject::GetGlobalObjects().GetByIndex(i);

			if (!object)
				continue;

			if (object->GetFullName() == name)
				return reinterpret_cast<T*>(object);
		}
		return nullptr;
	}

	template<typename T>
	static T* FindObject()
	{
		auto v = T::StaticClass();
		for (int32_t i = 0; i < UObject::GetGlobalObjects().Count(); ++i)
		{
			auto object = UObject::GetGlobalObjects().GetByIndex(i);

			if (!object)
				continue;

			if (object->IsA(v))
				return reinterpret_cast<T*>(object);
		}
		return nullptr;
	}

	bool IsA(UClass* cmp) const;

	bool IsDefaultObject() const;
};

class UField : public UObject
{
public:
	class UField* Next; // 0x0028(0x0008)
};

class UStruct : public UField
{
public:
	class UStruct*			SuperField;							// 0x0030(0x0008)
	class UField*			Children;							// 0x0038(0x0008)
	int						PropertySize;						// 0x0040(0x0004)
	PAD(0x14);
	int						MinAlignment;						// 0x0058(0x0004)
	PAD(0x4);
	class UProperty*		PropertyLink;						// 0x0060(0x0008)
	class UProperty*		RefLink;							// 0x0068(0x0008)
	class UProperty*		DestructorLink;						// 0x0070(0x0008)
	class UProperty*		PostConstructLink;					// 0x0078(0x0008)
	PAD(0x10);
};

class UFunction : public UStruct
{
public:
	uint32_t	FunctionFlags;			// 0x0090(0x0004)
	uint16_t	RepOffset;				// 0x0094(0x0002)
	char		NumParms;				// 0x0096(0x0001)
	PAD(0x1);
	uint16_t	ParmsSize;				// 0x0098(0x0002)
	uint16_t	ReturnValueOffset;		// 0x009A(0x0002)
	uint16_t	RPCId;					// 0x009C(0x0002)
	uint16_t	RPCResponseId;			// 0x009E(0x0002)
	UProperty*	FirstPropertyToInit;	// 0x00A0(0x0008)
	void*		Func;					// 0x00A8(0x0008)

	bool IsClientToServerRPC() const
	{
		return (this->FunctionFlags & FUNC_Net) &&
			(this->FunctionFlags & FUNC_NetServer);
	}
};

class UProperty : public UField
{
public:
	PAD(0x4);
	int32_t		ElementSize;	// 0x0034(0x0004)
	PAD(0xC);
	FName		RepNotifyFunc;	// 0x0044(0x0010)
	int32_t		Offset;			// 0x004C(0x0004)
};

class UClass : public UStruct
{
public:
	PAD(0x10);
	uint32_t		ClassFlags;			// 0x00A0
	PAD(0x4);
	uint64_t		ClassCastFlags;		// 0x00A8
	PAD(0x48);
	class UObject*	ClassDefaultObject; // 0x00F8
};

class UObjectProperty
{
public:
	PAD(0x70);
	class UClass* PropertyClass;

	static UClass* StaticClass();
};

class AShooterPlayerController
{
public:
	static UClass* StaticClass()
	{
		static UClass* ptr = nullptr;
		if (!ptr)
			ptr = UObject::FindObject<UClass>("Class ShooterGame.ShooterPlayerController");

		return ptr;
	}
};