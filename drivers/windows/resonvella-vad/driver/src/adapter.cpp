#include "adapter.h"
#include "miniport_topology.h"
#include "miniport_wave_rt.h"

// constinit is load-bearing, not decoration: a dynamic initialiser here would never run
// (kernel drivers have no CRT startup), so the cable would come up with garbage state.
// The keyword turns that into a compile error instead of a boot-time mystery.
constinit ResonvellaVirtualCable ResonvellaAdapter::cable_{};
constinit ResonvellaMasterClock ResonvellaAdapter::master_clock_{};

ResonvellaAdapter::ResonvellaAdapter() noexcept = default;
ResonvellaAdapter::~ResonvellaAdapter() = default;

ResonvellaVirtualCable* ResonvellaAdapter::Cable() noexcept { return &cable_; }
ResonvellaMasterClock* ResonvellaAdapter::MasterClock() noexcept { return &master_clock_; }

void ResonvellaAdapter::Shutdown() noexcept {
    cable_.Shutdown();
}

NTSTATUS ResonvellaAdapter::Initialize(
    PDEVICE_OBJECT device_object,
    PIRP irp,
    PRESOURCELIST resource_list) {
    PAGED_CODE();

    master_clock_.Initialize();
    NTSTATUS status = cable_.Initialize();
    if (!NT_SUCCESS(status)) return status;

    // PcRegisterPhysicalConnection resolves subdevices through ISubdevice, which only
    // the port implements, so the port unknowns have to survive until both connections
    // are registered.
    PUNKNOWN render_topology = nullptr;
    PUNKNOWN render_wave = nullptr;
    PUNKNOWN capture_topology = nullptr;
    PUNKNOWN capture_wave = nullptr;

    status = InstallTopology(
        device_object, irp, resource_list,
        L"ResonvellaRenderTopology", false, &render_topology);

    if (NT_SUCCESS(status)) {
        status = InstallWave(
            device_object, irp, resource_list,
            L"ResonvellaRenderWave", false, &render_wave);
    }
    if (NT_SUCCESS(status)) {
        status = InstallTopology(
            device_object, irp, resource_list,
            L"ResonvellaCaptureTopology", true, &capture_topology);
    }
    if (NT_SUCCESS(status)) {
        status = InstallWave(
            device_object, irp, resource_list,
            L"ResonvellaCaptureWave", true, &capture_wave);
    }

    if (NT_SUCCESS(status)) {
        status = PcRegisterPhysicalConnection(
            device_object,
            render_wave,
            ResonvellaWavePinBridge,
            render_topology,
            ResonvellaTopologyPinWave);
    }
    if (NT_SUCCESS(status)) {
        status = PcRegisterPhysicalConnection(
            device_object,
            capture_topology,
            ResonvellaTopologyPinWave,
            capture_wave,
            ResonvellaWavePinBridge);
    }

    if (render_topology != nullptr) render_topology->Release();
    if (render_wave != nullptr) render_wave->Release();
    if (capture_topology != nullptr) capture_topology->Release();
    if (capture_wave != nullptr) capture_wave->Release();

    if (!NT_SUCCESS(status)) {
        MD_TRACE_ERROR("adapter initialization failed: 0x%08X", status);
    }
    return status;
}

NTSTATUS ResonvellaAdapter::InstallWave(
    PDEVICE_OBJECT device_object,
    PIRP irp,
    PRESOURCELIST resource_list,
    PCWSTR name,
    bool capture,
    PUNKNOWN* port_unknown) {
    PAGED_CODE();

    *port_unknown = nullptr;

    PPORT port = nullptr;
    NTSTATUS status = PcNewPort(
        &port,
        CLSID_PortWaveRT);
    if (!NT_SUCCESS(status)) return status;

    auto* miniport = new (
        POOL_FLAG_NON_PAGED,
        RESONVELLA_POOLTAG)
        ResonvellaMiniportWaveRT(
            nullptr,
            capture,
            &cable_);
    if (miniport == nullptr) {
        port->Release();
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    miniport->AddRef();
    status = port->Init(
        device_object,
        irp,
        PMINIPORT(miniport),
        nullptr,
        resource_list);
    if (NT_SUCCESS(status)) {
        // PcRegisterSubdevice only reads Name, and every caller passes a literal.
        status = PcRegisterSubdevice(
            device_object,
            const_cast<PWSTR>(name),
            port);
    }
    if (NT_SUCCESS(status)) {
        status = port->QueryInterface(
            IID_IUnknown,
            reinterpret_cast<PVOID*>(port_unknown));
    }

    miniport->Release();
    port->Release();
    return status;
}

NTSTATUS ResonvellaAdapter::InstallTopology(
    PDEVICE_OBJECT device_object,
    PIRP irp,
    PRESOURCELIST resource_list,
    PCWSTR name,
    bool capture,
    PUNKNOWN* port_unknown) {
    PAGED_CODE();

    *port_unknown = nullptr;

    PPORT port = nullptr;
    NTSTATUS status = PcNewPort(
        &port,
        CLSID_PortTopology);
    if (!NT_SUCCESS(status)) return status;

    auto* miniport = new (
        POOL_FLAG_NON_PAGED,
        RESONVELLA_POOLTAG)
        ResonvellaMiniportTopology(
            nullptr,
            capture);
    if (miniport == nullptr) {
        port->Release();
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    miniport->AddRef();
    status = port->Init(
        device_object,
        irp,
        PMINIPORT(miniport),
        nullptr,
        resource_list);
    if (NT_SUCCESS(status)) {
        status = PcRegisterSubdevice(
            device_object,
            const_cast<PWSTR>(name),
            port);
    }
    if (NT_SUCCESS(status)) {
        status = port->QueryInterface(
            IID_IUnknown,
            reinterpret_cast<PVOID*>(port_unknown));
    }

    miniport->Release();
    port->Release();
    return status;
}
