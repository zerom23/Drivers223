#pragma once
#include "definitons.h"

PVOID get_system_module_base(const char* module_base);
PVOID get_system_module_export(const char* module_name, LPCSTR routine_name);
bool write_memory(void* address, void* buffer, size_t size);
bool write_to_read_only_memory(void* address, void* buffer, size_t size);

#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <string>
#include <string_view>
#include <psapi.h>
#include <cstdint>

#pragma comment(lib, "psapi.lib")

class Memory {
private:
    std::uintptr_t processId = 0;
    HANDLE processHandle = nullptr;

public:
    static std::uintptr_t FindProcessId(const std::string_view processName)
    {
        PROCESSENTRY32 entry{};
        entry.dwSize = sizeof(PROCESSENTRY32);

        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE)
            return 0;

        if (Process32First(snapshot, &entry)) {
            do {
                if (processName == std::string_view(entry.szExeFile)) {
                    CloseHandle(snapshot);
                    return entry.th32ProcessID;
                }
            } while (Process32Next(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return 0;
    }

    std::uintptr_t GetModuleAddress(const std::string_view moduleName) const noexcept
    {
        MODULEENTRY32 entry{};
        entry.dwSize = sizeof(MODULEENTRY32);

        HANDLE snapshot = CreateToolhelp32Snapshot(
            TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
            processId
        );

        if (snapshot == INVALID_HANDLE_VALUE)
            return 0;

        if (Module32First(snapshot, &entry)) {
            do {
                if (moduleName == std::string_view(entry.szModule)) {
                    CloseHandle(snapshot);
                    return reinterpret_cast<std::uintptr_t>(entry.modBaseAddr);
                }
            } while (Module32Next(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return 0;
    }

    ~Memory()
    {
        if (processHandle)
            CloseHandle(processHandle);
    }

    void Attach(std::uintptr_t pid)
    {
        processId = pid;
        processHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, static_cast<DWORD>(pid));
    }

    HANDLE GetHandle() const
    {
        return processHandle;
    }
};

template <typename T>
T Read(HANDLE processHandle, const std::uintptr_t& address)
{
    T value{};
    ReadProcessMemory(processHandle, reinterpret_cast<const void*>(address), &value, sizeof(T), nullptr);
    return value;
}

template <typename T>
void Write(HANDLE processHandle, const std::uintptr_t& address, const T& value)
{
    WriteProcessMemory(processHandle, reinterpret_cast<void*>(address), &value, sizeof(T), nullptr);
}