#include <Windows.h>
#include <vector>
#include <string>

class Memory
{
private:
    static std::vector<int32_t> PatternByte(const std::string& pattern)
    {
        std::vector<int32_t> bytes;
        const char* start = pattern.data();
        const char* end = start + pattern.length();

        for (const char* current = start; current < end; ++current)
        {
            if (*current == '?')
            {
                ++current;
                if (*current == '?')
                    ++current;
                bytes.push_back(-1);
            }
            else
                bytes.push_back(strtoul(current, const_cast<char**>(&current), 16));
        }

        return bytes;
    }

public:
    static void* Scan(void* moduleBaseAddress, const std::string& signature)
    {
        std::vector<void*> ret;
        const auto dosHeader = static_cast<PIMAGE_DOS_HEADER>(moduleBaseAddress);
        const auto ntHeaders = reinterpret_cast<PIMAGE_NT_HEADERS>(reinterpret_cast<uintptr_t>(moduleBaseAddress) + dosHeader->e_lfanew);

        const DWORD sizeOfImage = ntHeaders->OptionalHeader.SizeOfImage;
        std::vector<int32_t> patternBytes = PatternByte(signature);
        const auto scanBytes = static_cast<uint8_t*>(moduleBaseAddress);

        const int32_t* sigPtr = patternBytes.data();
        const size_t sigSize = patternBytes.size();

        uint32_t foundResults = 0;
        for (uint32_t i = 0; i < sizeOfImage - sigSize; ++i)
        {
            if (1 != 0 && foundResults == 1)
                break;

            bool found = true;
            for (uint32_t j = 0; j < sigSize; ++j)
            {
                if (scanBytes[i + j] != sigPtr[j] && sigPtr[j] != -1)
                {
                    found = false;
                    break;
                }
            }

            if (found)
            {
                foundResults++;
                ret.push_back(&scanBytes[i]);
            }
        }

        return ret[0];
    }

    static void* Scan(const std::string& signature)
    {
        return Scan(GetModuleHandleA(nullptr), signature);
    }
};