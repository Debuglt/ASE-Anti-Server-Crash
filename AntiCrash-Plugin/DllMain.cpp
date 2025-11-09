#include <Windows.h>
#include <MinHook.h>
#include <mutex>
#include <unordered_map>

#include "SDK/SDK.h"
#include "Memory.h"

static UFunction* g_LastFunction = nullptr;

void* pProcessEvent = nullptr;

// Original UObject::ProcessEvent
void (*oProcessEvent)(UObject* Object, UFunction* Function, void* Parms) = nullptr;

// Block (CDO) RPC hanlder
static inline bool BlockRPC(UObject* Object, UFunction* Function, void* Params)
{
    if (!Object || !Function || !Params)
        return false;

    // Only care about client -> server RPCs
    if (!Function->IsClientToServerRPC())
        return false;

    // Block if called on CDO
    if (Object->IsDefaultObject())
        return true;

    // ---- Cache ----
    struct CacheEntry
    {
        std::vector<int32_t> Offsets;
        bool Initialized = false;
    };

    static std::unordered_map<UFunction*, CacheEntry> Cache;
    static std::mutex CacheMutex;

    CacheEntry* Entry = nullptr;
    {
        std::lock_guard<std::mutex> Lock(CacheMutex);

        auto& C = Cache[Function];

        if (!C.Initialized)
        {
            //LOG("[%s] Initializing cache...", Function->GetName().c_str());

            // Build cache
            for (UProperty* Prop = (UProperty*)Function->Children; Prop; Prop = (UProperty*)Prop->Next)
            {
                if (Prop->IsA(UObjectProperty::StaticClass()))
                {
                    //LOG("[%s] Pushing new property: %s @ %d", Function->GetName().c_str(), Prop->GetFullName().c_str(), Prop->Offset);
                    C.Offsets.push_back(Prop->Offset);
                }
            }

            //LOG("[%s] Cache initialized...", Function->GetName().c_str());
            C.Initialized = true;
        }

        Entry = &C;
    }

    // ---- Fast Path ----
    for (int32_t Offset : Entry->Offsets)
    {
        UObject* Obj = *(UObject**)((uint8_t*)Params + Offset);

        if (Obj && Obj->IsDefaultObject())
            return true;
    }

    return false;
}

// Hooked UObject::ProcessEvent
void hProcessEvent(UObject* Object, UFunction* Function, void* Parms)
{
    // (OPTIONAL) CACHE LAST CALLED FUNCTION FOR CRASH LOGGING
    // -> Call Function->GetFullName() on crash to print!
    g_LastFunction = Function;

    // Skip malicious (CDO) RPCs
    if (BlockRPC(Object, Function, Parms))
        return;

    return oProcessEvent(Object, Function, Parms);
}

DWORD WINAPI PluginEntry(LPVOID)
{
    // Initialize MinHook
    if (MH_Initialize() != MH_OK)
        return 1;

    // Initialize SDK (IMPORTANT)
    if (!InitializeSDK())
        return 1;

    // Initialize target hook address
    pProcessEvent =
        Memory::Scan("40 55 53 56 57 41 54 41 56 41 57 48 81 EC ? ? ? ? 48 8D 6C 24 ? 48 C7 45 ? ? ? ? ? 48 8B 05 ? ? ? ? 48 33 C5 48 89 85 ? ? ? ? 49 8B F0 48 8B FA 4C 8B F1 8B 41 08 C1 E8 0E A8 01 0F 85 ? ? ? ?");

    // Setup anti crash hook
    if (MH_CreateHook(pProcessEvent, hProcessEvent, reinterpret_cast<LPVOID*>(&oProcessEvent)) != MH_OK ||
        MH_EnableHook(pProcessEvent) != MH_OK)
        return 1;

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        // Disable DLL_THREAD_ATTACH / DLL_THREAD_DETACH
        DisableThreadLibraryCalls(hModule);

        // Spawn entry thread
        HANDLE hThread = CreateThread(nullptr, NULL, PluginEntry, nullptr, NULL, nullptr);
        if (hThread)
            CloseHandle(hThread);

        break;
    }
    default: break;
    }

    return TRUE;
}