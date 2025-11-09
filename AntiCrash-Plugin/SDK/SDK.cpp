#include "SDK.h"

bool InitializeSDK(uintptr_t GObjects, uintptr_t GNames)
{
    if (!GObjects || !GNames)
        return false;

    uintptr_t GameBase = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    UObject::GObjects = reinterpret_cast<FChunkedFixedUObjectArray*>(GameBase + GObjects);
    FName::GNames = reinterpret_cast<TNameEntryArray*>(GameBase + GNames);

    return true;
}

/* ---------------- FChunkedFixedUObjectArray ---------------- */

int32_t FChunkedFixedUObjectArray::AllocateSerialNumber(int32_t Index)
{
    return pAllocateSerialNumber(this, Index);
}

int32_t FChunkedFixedUObjectArray::Count() const
{
    return 238300;
}

int32_t FChunkedFixedUObjectArray::Max() const
{
    return MaxElements;
}

FUObjectItem* FChunkedFixedUObjectArray::GetObjectPtr(int32_t Index) const
{
    const int32_t ChunkIndex = Index / NumElementsPerChunk;
    const int32_t WithinChunkIndex = Index % NumElementsPerChunk;

    if (ChunkIndex > NumChunks || Index > MaxElements)
        return nullptr;

    FUObjectItem* Chunk = Objects[ChunkIndex];

    if (!Chunk)
        return nullptr;

    return Chunk + WithinChunkIndex;
}

UObject* FChunkedFixedUObjectArray::GetByIndex(int32_t Index) const
{
    FUObjectItem* Item = GetObjectPtr(Index);

    if (!Item)
        return nullptr;

    return Item->Object;
}

/* ---------------- FName ---------------- */

FName::FName()
{
    ComparisonIndex = 0;
    Number = 0;
}

FName::FName(int32_t i)
{
    ComparisonIndex = i;
    Number = 0;
}

FName::FName(const char* name)
{
    Number = 0;

    for (int i = 0; i < GetGlobalNames().Count(); i++)
    {
        auto Entry = GetGlobalNames()[i];

        if (Entry && Entry->GetAnsiName() == name)
        {
            ComparisonIndex = i;
            return;
        }
    }
}

FName::FName(const wchar_t* name)
{
    Number = 0;

    for (int i = 0; i < GetGlobalNames().Count(); i++)
    {
        auto Entry = GetGlobalNames()[i];

        if (Entry && Entry->GetWideName() == name)
        {
            ComparisonIndex = i;
            return;
        }
    }
}

TNameEntryArray& FName::GetGlobalNames()
{
    return *GNames;
}

std::string FName::GetNameA() const
{
    return GetGlobalNames()[ComparisonIndex]->GetAnsiName();
}

std::wstring FName::GetNameW() const
{
    return GetGlobalNames()[ComparisonIndex]->GetWideName();
}

std::string FName::GetName() const
{
    return GetNameA();
}

/* ---------------- UObject ---------------- */

FChunkedFixedUObjectArray& UObject::GetGlobalObjects()
{
    return *GObjects;
}

bool UObject::IsDefaultObject() const
{
    return (Flags & EObjectFlags::RF_ClassDefaultObject) != 0;
}

std::string UObject::GetName() const
{
    std::string name(Name.GetName());
    if (Name.Number > 0)
        name += '_' + std::to_string(Name.Number);

    auto pos = name.rfind('/');
    if (pos == std::string::npos)
        return name;
    
    return name.substr(pos + 1);
}

std::string UObject::GetFullName() const
{
    std::string name;
    if (Class != nullptr)
    {
        std::string temp;
        for (auto p = Outer; p; p = p->Outer)
        {
            temp = p->GetName() + "." + temp;
        }
        UObject* oClass = (UObject*)Class;
        name = oClass->GetName();
        name += " ";
        name += temp;
        name += GetName();
    }
    return name;
}

bool UObject::IsA(UClass* cmp) const
{
    for (auto s = Class; s; s = (UClass*)s->SuperField)
    {
        if (s == cmp)
            return true;
    }

    return false;
}

/* ---------------- UObjectProperty ---------------- */

UClass* UObjectProperty::StaticClass()
{
    static UClass* ptr = nullptr;
    if (!ptr)
        ptr = UObject::FindObject<UClass>("Class CoreUObject.ObjectProperty");

    return ptr;
}
