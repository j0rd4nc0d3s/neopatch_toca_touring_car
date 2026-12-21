/* TOCA 1.1a DirectInput 5 compatibility for Xidi virtual devices only. */
#define DIRECTINPUT_VERSION 0x0500
#include "xidi.h"
#include <dinput.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
extern void tf_log_str(const char *);
typedef IDirectInputDevice2A Device;
typedef IDirectInputEffect Effect;

static int virtual_guid(const GUID *id)
{
    return LOWORD(id->Data1)==0xffff && HIWORD(id->Data1)>=1 && HIWORD(id->Data1)<=4 &&
           !id->Data2 && !id->Data3 && !memcmp(id->Data4,"XIDIVC\0",8);
}

static int prepare_retry(REFGUID id,LPCDIEFFECT p,DIEFFECT *copy,DIPERIODIC *wave)
{
    if (!p || p->dwSize!=sizeof *p || p->dwFlags!=0x12 || p->cAxes!=2 ||
        !p->lpvTypeSpecificParams) return 0;
    *copy=*p;
    if (IsEqualGUID(id,&GUID_ConstantForce) && !p->dwDuration &&
        p->cbTypeSpecificParams==sizeof(DICONSTANTFORCE) &&
        !((const DICONSTANTFORCE *)p->lpvTypeSpecificParams)->lMagnitude) {
        copy->dwDuration=1000;
        return 1;
    }
    if (IsEqualGUID(id,&GUID_Sine) && p->dwDuration==INFINITE &&
        p->cbTypeSpecificParams==sizeof *wave) {
        *wave=*(const DIPERIODIC *)p->lpvTypeSpecificParams;
        if (wave->dwPeriod || wave->dwMagnitude || wave->lOffset) return 0;
        wave->dwPeriod=1000;
        copy->lpvTypeSpecificParams=wave;
        return 1;
    }
    return 0;
}

/* One sine and one impact per virtual controller. TOCA creates, updates and releases
 * these on its game thread. Never change a physical wheel's parameters. */
static Effect *virtual_sines[4];
static Effect *virtual_impacts[4];

/* Apply sqrt to the normalized magnitude, preserving the original sign. */
static LONG impact_strength(LONG value)
{
    if (!value || value>=DI_FFNOMINALMAX || value<=-(LONG)DI_FFNOMINALMAX) return value;
    LONG magnitude=(LONG)(sqrt(fabs((double)value)*DI_FFNOMINALMAX)+0.5);
    return value<0?-magnitude:magnitude;
}

static int tracked_sine(Effect *fx)
{
    for (unsigned i=0;i<ARRAYSIZE(virtual_sines);i++)
        if (virtual_sines[i]==fx) return 1;
    return 0;
}

static HRESULT WINAPI effect(Device *self,REFGUID id,LPCDIEFFECT p,Effect **out,LPUNKNOWN outer)
{
    HRESULT hr=self->lpVtbl->CreateEffect(self,id,p,out,outer);
    if (!xidi_active() || outer || !out) return hr;
    DIDEVICEINSTANCEA device={.dwSize=sizeof device};
    if (hr==E_INVALIDARG && !*out) {
        DIEFFECT copy;
        DIPERIODIC wave;
        if (prepare_retry(id,p,&copy,&wave) &&
            self->lpVtbl->GetDeviceInfo(self,&device)==DI_OK &&
            virtual_guid(&device.guidInstance)) {
            hr=self->lpVtbl->CreateEffect(self,id,&copy,out,NULL);
            tf_log_str(SUCCEEDED(hr)?"Xidi: effect initialized\r\n":"Xidi: effect retry failed\r\n");
        }
    }
    Effect **slots=IsEqualGUID(id,&GUID_Sine)?virtual_sines:NULL;
    if (IsEqualGUID(id,&GUID_ConstantForce)) slots=virtual_impacts;
    if (slots && SUCCEEDED(hr) && *out) {
        if (!virtual_guid(&device.guidInstance) &&
            self->lpVtbl->GetDeviceInfo(self,&device)!=DI_OK) return hr;
        if (virtual_guid(&device.guidInstance))
            slots[HIWORD(device.guidInstance.Data1)-1]=*out;
    }
    return hr;
}
static HRESULT WINAPI update(Effect *self,LPCDIEFFECT p,DWORD flags)
{
    DIEFFECT copy;
    DIPERIODIC wave;
    /* TOCA's native impact pulse. Leave the game-owned descriptor intact. */
    if (flags==(DIEP_START|DIEP_DURATION|DIEP_DIRECTION|DIEP_TYPESPECIFICPARAMS) &&
        p && p->dwSize==sizeof *p && p->dwFlags==0x12 && p->dwDuration==50000 &&
        p->cAxes==2 && p->rglDirection && p->cbTypeSpecificParams==sizeof(DICONSTANTFORCE) &&
        p->lpvTypeSpecificParams && xidi_active()) {
        for (unsigned i=0;i<ARRAYSIZE(virtual_impacts);i++) {
            if (virtual_impacts[i]!=self) continue;
            memcpy(&copy,p,sizeof copy);
            copy.dwDuration=150000;
            DICONSTANTFORCE force=*(const DICONSTANTFORCE *)p->lpvTypeSpecificParams;
            force.lMagnitude=impact_strength(force.lMagnitude);
            copy.lpvTypeSpecificParams=&force;
            return self->lpVtbl->SetParameters(self,&copy,flags);
        }
    }
    if (p && (flags&DIEP_TYPESPECIFICPARAMS) && p->dwSize==sizeof *p &&
        p->cbTypeSpecificParams==sizeof wave && p->lpvTypeSpecificParams &&
        tracked_sine(self) && xidi_active()) {
        wave=*(const DIPERIODIC *)p->lpvTypeSpecificParams;
        if (wave.dwMagnitude>DI_FFNOMINALMAX) {
            wave.dwMagnitude=DI_FFNOMINALMAX;
            memcpy(&copy,p,sizeof copy);
            copy.lpvTypeSpecificParams=&wave;
            p=&copy;
        }
    }
    return self->lpVtbl->SetParameters(self,p,flags);
}

static ULONG WINAPI release(IUnknown *self)
{
    for (unsigned i=0;i<ARRAYSIZE(virtual_sines);i++)
        if ((IUnknown *)virtual_sines[i]==self) virtual_sines[i]=NULL;
    for (unsigned i=0;i<ARRAYSIZE(virtual_impacts);i++)
        if ((IUnknown *)virtual_impacts[i]==self) virtual_impacts[i]=NULL;
    return self->lpVtbl->Release(self);
}

/* Skip the vtable load, retain the instruction(s) pushing this, issue
 * call rel32 ending at the original return address. No relocated branches. */
typedef struct {
    unsigned rva;
    const char *bytes;
    unsigned length,skip,tail;
    void *observer;
} Probe;
#define P(va,bytes,skip,tail,fn) {(va)-0x400000,bytes,sizeof(bytes)-1,skip,tail,(void *)fn}
static const Probe probes[]={
    P(0x47ec03,"\x8b\x10\x51\xff\x52\x48",2,3,effect),
    P(0x47eca7,"\x8b\x10\x51\xff\x52\x48",2,3,effect),
    P(0x47ed37,"\x8b\x10\x51\xff\x52\x18",2,3,update),
    P(0x47eed2,"\x8b\x10\x51\xff\x52\x08",2,3,release),
    P(0x47edbc,"\x8b\x10\x51\xff\x52\x18",2,3,update),
    P(0x47ef07,"\x8b\x0a\x50\xff\x51\x08",2,3,release),
};
int xidi_ffb_install(unsigned char *image)
{
    /* All dispatches reside on a single page. Validate before writing. */
    unsigned char *page=image+0x7e000;
    DWORD old,tmp;
    for (unsigned i=0;i<ARRAYSIZE(probes);i++) {
        const Probe *p=&probes[i];
        if (p->length!=6 || p->skip+p->tail!=5 || memcmp(image+p->rva,p->bytes,p->length)) return 0;
    }
    if (!VirtualProtect(page,4096,PAGE_EXECUTE_READWRITE,&old)) return 0;
    for (unsigned i=0;i<ARRAYSIZE(probes);i++) {
        const Probe *p=&probes[i];
        unsigned char *site=image+p->rva;
        unsigned char *end=site+p->length;
        uint32_t rel=(uintptr_t)p->observer-(uintptr_t)end;
        memcpy(site,p->bytes+p->skip,p->length-p->skip-p->tail);
        end[-5]=0xe8;
        memcpy(end-4,&rel,4);
    }
    if (!VirtualProtect(page,4096,old,&tmp)) {
        for (unsigned i=0;i<ARRAYSIZE(probes);i++)
            memcpy(image+probes[i].rva,probes[i].bytes,probes[i].length);
        VirtualProtect(page,4096,old,&tmp);
        FlushInstructionCache(GetCurrentProcess(),page,4096);
        return 0;
    }
    FlushInstructionCache(GetCurrentProcess(),page,4096);
    return 1;
}
