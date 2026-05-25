#include <ntddk.h>

void DriverUnload(PDRIVER_OBJECT pDriverObject);  

NTSTATUS DriverEntry(PDRIVER_OBJECT pDriverObject, PUNICODE_STRING pRegistryPath)
{
    UNICODE_STRING DriverName, SymbolName;
    PDEVICE_OBJECT pDeviceObj;
    NTSTATUS NtRet2;

    RtlInitUnicodeString(&DriverName, L"\\Device\\Driver1");
    RtlInitUnicodeString(&SymbolName, L"\\DosDevices\\Driver1");

    NtRet2 = IoCreateDevice(pDriverObject, 0, &DriverName, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &pDeviceObj);
    if (!NT_SUCCESS(NtRet2)) {
        return NtRet2;
    }

    NtRet2 = IoCreateSymbolicLink(&SymbolName, &DriverName);
    if (!NT_SUCCESS(NtRet2)) {
        IoDeleteDevice(pDeviceObj);
        return NtRet2;
    }

    pDeviceObj->Flags |= DO_DIRECT_IO;
    pDeviceObj->Flags &= ~DO_DEVICE_INITIALIZING;

    pDriverObject->DriverUnload = DriverUnload;

    return STATUS_SUCCESS;
}

void DriverUnload(PDRIVER_OBJECT pDriverObject)
{
    UNICODE_STRING SymbolName;
    RtlInitUnicodeString(&SymbolName, L"\\DosDevices\\Driver1");

    IoDeleteSymbolicLink(&SymbolName);
    IoDeleteDevice(pDriverObject->DeviceObject);
}
