#include "power_management.h"
#include "adapter.h"
ResonvellaPowerManager::ResonvellaPowerManager(PUNKNOWN outer) noexcept:CUnknown(outer){}
NTSTATUS ResonvellaPowerManager::NonDelegatingQueryInterface(REFIID iid,PVOID* object){
    PAGED_CODE();if(!object)return STATUS_INVALID_PARAMETER;
    if(IsEqualGUIDAligned(iid,IID_IUnknown))*object=PUNKNOWN(PADAPTERPOWERMANAGEMENT(this));
    else if(IsEqualGUIDAligned(iid,IID_IAdapterPowerManagement))
        *object=PADAPTERPOWERMANAGEMENT(this);else *object=nullptr;
    if(*object){PUNKNOWN(*object)->AddRef();return STATUS_SUCCESS;}
    return STATUS_INVALID_PARAMETER;
}
// PortCls only ever passes a device power state here; POWER_STATE is a bare union with
// no discriminator, so reading it as anything else is undefined.
void ResonvellaPowerManager::PowerChangeState(POWER_STATE s){
    PAGED_CODE();
    ResonvellaAdapter::Cable()->Reset(ResonvellaResetReason::DriverPowerTransition);
    if(s.DeviceState==PowerDeviceD0)ResonvellaAdapter::MasterClock()->Reset();
}
NTSTATUS ResonvellaPowerManager::QueryPowerChangeState(POWER_STATE s){
    PAGED_CODE();UNREFERENCED_PARAMETER(s);return STATUS_SUCCESS;}
NTSTATUS ResonvellaPowerManager::QueryDeviceCapabilities(PDEVICE_CAPABILITIES c){
    PAGED_CODE();if(!c)return STATUS_INVALID_PARAMETER;
    c->DeviceD1=FALSE;c->DeviceD2=FALSE;c->WakeFromD0=FALSE;c->WakeFromD1=FALSE;
    c->WakeFromD2=FALSE;c->WakeFromD3=FALSE;return STATUS_SUCCESS;}
