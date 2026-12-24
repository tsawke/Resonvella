#include "adapter.h"

extern "C" DRIVER_INITIALIZE DriverEntry;

NTSTATUS ResonvellaAddDevice(
    _In_ PDRIVER_OBJECT driver_object,
    _In_ PDEVICE_OBJECT physical_device_object);

NTSTATUS ResonvellaStartDevice(
    _In_ PDEVICE_OBJECT device_object,
    _In_ PIRP irp,
    _In_ PRESOURCELIST resource_list);

namespace {
PDRIVER_UNLOAD g_portcls_unload = nullptr;
}

#pragma code_seg("PAGE")
extern "C"
void ResonvellaDriverUnload(PDRIVER_OBJECT driver_object) {
    PAGED_CODE();
    // PortCls tears the device down first; only then is it safe to release the ring the
    // stream DPCs were reading from. Without this the 64 KB of non-paged pool leaks on
    // every driver unload.
    if (g_portcls_unload != nullptr) {
        g_portcls_unload(driver_object);
    }
    ResonvellaAdapter::Shutdown();
}
#pragma code_seg()

#pragma code_seg("INIT")
extern "C"
NTSTATUS DriverEntry(
    PDRIVER_OBJECT driver_object,
    PUNICODE_STRING registry_path) {
    const NTSTATUS status = PcInitializeAdapterDriver(
        driver_object,
        registry_path,
        ResonvellaAddDevice);
    if (NT_SUCCESS(status)) {
        g_portcls_unload = driver_object->DriverUnload;
        driver_object->DriverUnload = ResonvellaDriverUnload;
    }
    return status;
}
#pragma code_seg()

#pragma code_seg("PAGE")
NTSTATUS ResonvellaAddDevice(
    PDRIVER_OBJECT driver_object,
    PDEVICE_OBJECT physical_device_object) {
    PAGED_CODE();
    return PcAddAdapterDevice(
        driver_object,
        physical_device_object,
        ResonvellaStartDevice,
        4,
        0);
}

NTSTATUS ResonvellaStartDevice(
    PDEVICE_OBJECT device_object,
    PIRP irp,
    PRESOURCELIST resource_list) {
    PAGED_CODE();

    auto* adapter = static_cast<ResonvellaAdapter*>(
        ExAllocatePool2(
            POOL_FLAG_NON_PAGED,
            sizeof(ResonvellaAdapter),
            RESONVELLA_POOLTAG));
    if (adapter == nullptr) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    new (adapter) ResonvellaAdapter();
    NTSTATUS status = adapter->Initialize(
        device_object,
        irp,
        resource_list);

    // The adapter object contains no per-device state after registration;
    // the shared cable has static lifetime. Release the temporary installer.
    adapter->~ResonvellaAdapter();
    ExFreePoolWithTag(adapter, RESONVELLA_POOLTAG);
    return status;
}
#pragma code_seg()
