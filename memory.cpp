#include "memory.h"

PVOID find_export_by_name(PVOID module_base, LPCSTR routine_name) {
    if (!module_base || !routine_name) return NULL;

    auto dos_header = (PIMAGE_DOS_HEADER)module_base;
    auto nt_headers = (PIMAGE_NT_HEADERS)((ULONG_PTR)module_base + dos_header->e_lfanew);
    auto export_dir = (PIMAGE_EXPORT_DIRECTORY)((ULONG_PTR)module_base +
        nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress);

    auto names = (ULONG*)((ULONG_PTR)module_base + export_dir->AddressOfNames);
    auto funcs = (ULONG*)((ULONG_PTR)module_base + export_dir->AddressOfFunctions);
    auto ordinals = (USHORT*)((ULONG_PTR)module_base + export_dir->AddressOfNameOrdinals);

    for (ULONG i = 0; i < export_dir->NumberOfNames; i++) {
        auto func_name = (LPCSTR)((ULONG_PTR)module_base + names[i]);
        if (_stricmp(func_name, routine_name) == 0) {
            return (PVOID)((ULONG_PTR)module_base + funcs[ordinals[i]]);
        }
    }
    return NULL;
}

PVOID get_system_module_base(const char* module_name) {
    ULONG bytes = 0;
    NTSTATUS status = ZwQuerySystemInformation(SystemModuleInformation, NULL, 0, &bytes);

    if (!bytes)
        return NULL;

    PRTL_PROCESS_MODULES modules = (PRTL_PROCESS_MODULES)ExAllocatePoolWithTag(NonPagedPool, bytes, 0x4e554c4c);

    if (!modules)
        return NULL;

    status = ZwQuerySystemInformation(SystemModuleInformation, modules, bytes, &bytes);

    if (!NT_SUCCESS(status)) {
        ExFreePoolWithTag(modules, 0x4e554c4c);
        return NULL;
    }

    PRTL_PROCESS_MODULE_INFORMATION module = modules->Modules;
    PVOID module_base = NULL;

    for (ULONG i = 0; i < modules->NumberOfModules; i++) {
        if (strcmp((char*)module[i].FullPathName, module_name) == 0) {
            module_base = module[i].ImageBase;
            break;
        }
    }

    if (modules)
        ExFreePoolWithTag(modules, 0x4e554c4c);

    return module_base;
}

PVOID get_system_module_export(const char* module_name, LPCSTR routine_name) {
    PVOID module_base = get_system_module_base(module_name);
    if (!module_base)
        return NULL;

    return find_export_by_name(module_base, routine_name);
}

bool write_memory(void* address, void* buffer, size_t size) {
    memcpy(address, buffer, size);
    return true; 
}

bool write_to_read_only_memory(void* address, void* buffer, size_t size) {
    PMDL Mdl = IoAllocateMdl(address, size, FALSE, FALSE, FALSE);

    if (!Mdl)
        return false;

    MmProbeAndLockPages(Mdl, KernelMode, IoReadAccess);
    PVOID Mapping = MmMapLockedPagesSpecifyCache(Mdl, KernelMode, MmNonCached, NULL, FALSE, NormalPagePriority);

    if (!Mapping) {
        MmUnlockPages(Mdl);
        IoFreeMdl(Mdl);
        return false;
    }

    MmProtectMdlSystemAddress(Mdl, PAGE_READWRITE);
    write_memory(Mapping, buffer, size);
    MmUnmapLockedPages(Mapping, Mdl);
    MmUnlockPages(Mdl);
    IoFreeMdl(Mdl);

    return true;
}
