#include "fflag_handler.hpp"
#include <TlHelp32.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <filesystem>
#include <winternl.h>

namespace fs = std::filesystem;

typedef NTSTATUS(WINAPI* pfnNtWriteVirtualMemory)(
    HANDLE ProcessHandle,
    PVOID BaseAddress,
    PVOID Buffer,
    ULONG_PTR NumberOfBytesToWrite,
    PULONG_PTR NumberOfBytesWritten
    );

const DWORD PROCESS_ACCESS_STEALTH = 0x0008 | 0x0010 | 0x0020;

ExternalFFlagHandler::ExternalFFlagHandler()
    : m_hProcess(nullptr), m_processId(0), m_baseAddress(0) {
}

ExternalFFlagHandler::~ExternalFFlagHandler() {
    if (m_hProcess) {
        CloseHandle(m_hProcess);
    }
}

uintptr_t ExternalFFlagHandler::GetModuleBaseAddress(DWORD pid, const wchar_t* modName) {
    uintptr_t modBaseAddr = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W modEntry;
        modEntry.dwSize = sizeof(modEntry);
        if (Module32FirstW(hSnap, &modEntry)) {
            do {
                if (!_wcsicmp(modEntry.szModule, modName)) {
                    modBaseAddr = reinterpret_cast<uintptr_t>(modEntry.modBaseAddr);
                    break;
                }
            } while (Module32NextW(hSnap, &modEntry));
        }
        CloseHandle(hSnap);
    }
    return modBaseAddr;
}

bool ExternalFFlagHandler::Initialize() {
    HWND hwnd = FindWindowA(nullptr, "Roblox");
    if (!hwnd) return false;

    GetWindowThreadProcessId(hwnd, &m_processId);
    if (!m_processId) return false;

    m_hProcess = OpenProcess(PROCESS_ACCESS_STEALTH | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, m_processId);
    if (!m_hProcess) {
        m_hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, m_processId);
        if (!m_hProcess) return false;
    }

    m_baseAddress = GetModuleBaseAddress(m_processId, L"RobloxPlayerBeta.exe");
    return m_baseAddress != 0;
}

uintptr_t ExternalFFlagHandler::GetRobloxBase() {
    return m_baseAddress;
}

bool ExternalFFlagHandler::LoadOffsetsFromFile(const std::string& hppFilePath) {
    std::ifstream file(hppFilePath);
    if (!file.is_open()) {
        std::cout << "[-] Could not open offsets file: " << hppFilePath << "\n";
        return false;
    }

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    std::regex rvaRegex(R"((?:inline\s+constexpr\s+)?uintptr_t\s+([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(0x[0-9a-fA-F]+))");
    auto iter = std::sregex_iterator(content.begin(), content.end(), rvaRegex);
    auto end = std::sregex_iterator();

    m_flagRvaMap.clear();
    int count = 0;

    for (auto i = iter; i != end; ++i) {
        std::smatch match = *i;
        std::string flagName = match[1].str();
        uintptr_t rva = std::stoull(match[2].str(), nullptr, 16);

        m_flagRvaMap[flagName] = rva;
        count++;
    }

    std::cout << "[+] Dynamically loaded " << count << " flag offsets into memory map!\n";
    return count > 0;
}

std::string ExternalFFlagHandler::StripFlagPrefix(const std::string& fullName) {
    const std::string prefixes[] = { "DFInt", "FInt", "DFFlag", "FFlag", "DFString", "FString", "Log" };
    for (const auto& pfx : prefixes) {
        if (fullName.rfind(pfx, 0) == 0) {
            return fullName.substr(pfx.length());
        }
    }
    return fullName;
}

uintptr_t ExternalFFlagHandler::GetRvaFromCleanName(const std::string& cleanName) {
    auto it = m_flagRvaMap.find(cleanName);
    if (it != m_flagRvaMap.end()) {
        return it->second;
    }
    return 0;
}

bool ExternalFFlagHandler::IsMemoryWritable(uintptr_t address, size_t size) {
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQueryEx(m_hProcess, reinterpret_cast<LPCVOID>(address), &mbi, sizeof(mbi)) == 0) {
        return false;
    }
    if (mbi.State != MEM_COMMIT) return false;
    DWORD protect = mbi.Protect;
    return (protect & PAGE_READWRITE) ||
        (protect & PAGE_WRITECOPY) ||
        (protect & PAGE_EXECUTE_READWRITE) ||
        (protect & PAGE_EXECUTE_WRITECOPY);
}

bool ExternalFFlagHandler::WriteRaw(uintptr_t address, const void* data, size_t size) {
    if (!m_hProcess || !address) return false;

    // NtWriteVirtualMemory bypass implementation
    HMODULE hNtdll = GetModuleHandleA("ntdll.dll");
    if (hNtdll) {
        auto NtWriteVirtualMemory = (pfnNtWriteVirtualMemory)GetProcAddress(hNtdll, "NtWriteVirtualMemory");
        if (NtWriteVirtualMemory) {
            ULONG_PTR bytesWritten = 0;
            NTSTATUS status = NtWriteVirtualMemory(
                m_hProcess,
                reinterpret_cast<PVOID>(address),
                const_cast<PVOID>(data),
                size,
                &bytesWritten
            );
            if (status == 0 && bytesWritten == size) {
                return true;
            }
        }
    }

    DWORD oldProtect;
    if (!VirtualProtectEx(m_hProcess, reinterpret_cast<LPVOID>(address), size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        return false;
    }

    SIZE_T bytesWritten = 0;
    bool success = WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(address), data, size, &bytesWritten) && bytesWritten == size;

    VirtualProtectEx(m_hProcess, reinterpret_cast<LPVOID>(address), size, oldProtect, &oldProtect);
    return success;
}

bool ExternalFFlagHandler::SetFlagInt(uintptr_t rva, int value) {
    uintptr_t absAddr = m_baseAddress + rva;
    return WriteRaw(absAddr, &value, sizeof(int));
}

bool ExternalFFlagHandler::SetFlagBool(uintptr_t rva, bool value) {
    uintptr_t absAddr = m_baseAddress + rva;
    int valInt = value ? 1 : 0;
    return WriteRaw(absAddr, &valInt, sizeof(int));
}

bool ExternalFFlagHandler::SetFlagFloat(uintptr_t rva, float value) {
    uintptr_t absAddr = m_baseAddress + rva;
    return WriteRaw(absAddr, &value, sizeof(float));
}

bool ExternalFFlagHandler::InjectFlagsFromJson(const std::string& jsonFilePath) {
    std::ifstream file(jsonFilePath);
    if (!file.is_open()) {
        std::cout << "[-] Failed to open JSON file path: " << jsonFilePath << "\n";
        return false;
    }

    std::string jsonContent((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();

    std::regex jsonPairRegex(R"REGEX("(.*?)":\s*(-?\d+(\.\d+)?|true|false|\".*?\"))REGEX");
    auto wordsBegin = std::sregex_iterator(jsonContent.begin(), jsonContent.end(), jsonPairRegex);
    auto wordsEnd = std::sregex_iterator();

    int totalFlags = 0;
    int injectedCount = 0;

    for (std::sregex_iterator i = wordsBegin; i != wordsEnd; ++i) {
        std::smatch match = *i;
        std::string fullKey = match[1].str();
        std::string rawValue = match[2].str();

        totalFlags++;

        if (!rawValue.empty() && rawValue.front() == '"' && rawValue.back() == '"') {
            continue;
        }

        std::string cleanName = StripFlagPrefix(fullKey);
        uintptr_t rva = GetRvaFromCleanName(cleanName);
        if (rva == 0) {
            continue;
        }

        bool success = false;
        if (rawValue == "true" || rawValue == "false") {
            bool val = (rawValue == "true");
            success = SetFlagBool(rva, val);
        }
        else if (rawValue.find('.') != std::string::npos) {
            try {
                float val = std::stof(rawValue);
                success = SetFlagFloat(rva, val);
            }
            catch (...) {}
        }
        else {
            try {
                int val = std::stoi(rawValue);
                success = SetFlagInt(rva, val);
            }
            catch (...) {}
        }

        if (success) {
            injectedCount++;
        }
    }

    std::cout << "\n========================================\n";
    std::cout << "[*] Injection Summary: Successfully injected " << injectedCount << " out of " << totalFlags << " total flags found in JSON.\n";
    std::cout << "==========================================\n";

    return injectedCount > 0;
}