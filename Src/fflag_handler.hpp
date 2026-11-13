#pragma once
#include <windows.h>
#include <string>
#include <unordered_map>

class ExternalFFlagHandler {
private:
    HANDLE m_hProcess;
    DWORD m_processId;
    uintptr_t m_baseAddress;
    std::unordered_map<std::string, uintptr_t> m_flagRvaMap;

    uintptr_t GetModuleBaseAddress(DWORD pid, const wchar_t* modName);
    bool IsMemoryWritable(uintptr_t address, size_t size);
    bool WriteRaw(uintptr_t address, const void* data, size_t size);

public:
    ExternalFFlagHandler();
    ~ExternalFFlagHandler();

    bool Initialize();
    uintptr_t GetRobloxBase();
    bool LoadOffsetsFromFile(const std::string& hppFilePath);
    std::string StripFlagPrefix(const std::string& fullName);
    uintptr_t GetRvaFromCleanName(const std::string& cleanName);

    bool SetFlagInt(uintptr_t rva, int value);
    bool SetFlagBool(uintptr_t rva, bool value);
    bool SetFlagFloat(uintptr_t rva, float value);
    bool InjectFlagsFromJson(const std::string& jsonFilePath);
};