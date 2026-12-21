/* Standalone x86 harness. Never link this into the proxy. */
#include <assert.h>
#include <stdio.h>
#include "../src/xidi.c"
static int interrupt_load;
static DWORD WINAPI concurrent(void *unused)
{
    (void)unused;
    assert(!xidi_create());
    return 0;
}
void tf_log_str(const char *s)
{
    fputs(s,stdout);
    fflush(stdout);
    if (interrupt_load && state==LOADING) {
        if (interrupt_load==1) assert(!xidi_create());
        else {
            HANDLE thread=CreateThread(NULL,0,concurrent,NULL,0,NULL);
            assert(thread && WaitForSingleObject(thread,5000)==WAIT_OBJECT_0);
            CloseHandle(thread);
        }
        interrupt_load=0;
    }
}

#include "../src/xidi_ffb.c"

static LONG captured;
static HRESULT WINAPI capture(Effect *self,LPCDIEFFECT p,DWORD flags)
{
    (void)self;
    assert(flags==0x20000141 && p->dwDuration==150000);
    captured=((DICONSTANTFORCE *)p->lpvTypeSpecificParams)->lMagnitude;
    return S_OK;
}
static void check_impacts(void)
{
    IDirectInputEffectVtbl methods={.SetParameters=capture};
    Effect fake={&methods};
    LONG dir[]={0,-100};
    DICONSTANTFORCE force={0};
    DIEFFECT e={.dwSize=sizeof e,.dwFlags=0x12,.dwDuration=50000,.cAxes=2,
                .rglDirection=dir,.cbTypeSpecificParams=sizeof force,.lpvTypeSpecificParams=&force};
    const LONG samples[][2]={{3822,6182},{2631,5129},{10000,10000},{10000,10000},
                             {3197,5654},{2676,5173},{0,0},{-2631,-5129}};
    for (LONG v=1;v<=10000;v++) {
        assert(impact_strength(v)>=impact_strength(v-1));
        assert(impact_strength(v)<=10000 && impact_strength(-v)==-impact_strength(v));
    }
    virtual_impacts[0]=&fake;
    state=XIDI_API;
    for (unsigned i=0;i<ARRAYSIZE(samples);i++) {
        force.lMagnitude=samples[i][0];
        assert(update(&fake,&e,0x20000141)==S_OK);
        assert(captured==samples[i][1] && force.lMagnitude==samples[i][0]);
        assert(e.dwDuration==50000 && e.lpvTypeSpecificParams==&force && dir[1]==-100);
    }
    virtual_impacts[0]=NULL;
    state=SYSTEM_API;
}
static int tested;
static BOOL CALLBACK inspect(LPCDIDEVICEINSTANCEA info,void *ctx)
{
    printf("device=%s\n",info->tszInstanceName);
    if (!strstr(info->tszInstanceName,"Xidi")) return DIENUM_CONTINUE;
    IDirectInputDeviceA *raw=NULL;
    Device *dev=NULL;
    assert(((IDirectInputA *)ctx)->lpVtbl->CreateDevice(ctx,&info->guidInstance,&raw,NULL)==S_OK);
    assert(raw->lpVtbl->QueryInterface(raw,&IID_IDirectInputDevice2A,(void **)&dev)==S_OK);
    release((IUnknown *)raw);
    DIDEVCAPS caps={.dwSize=sizeof caps};
    assert(dev->lpVtbl->GetCapabilities(dev,&caps)==S_OK);
    assert(caps.dwFlags&DIDC_FORCEFEEDBACK);
    assert(dev->lpVtbl->SetDataFormat(dev,&c_dfDIJoystick)==S_OK);
    HWND win=CreateWindowA("STATIC","A2",WS_OVERLAPPED,0,0,32,32,NULL,NULL,GetModuleHandleA(NULL),NULL);
    assert(win && dev->lpVtbl->SetCooperativeLevel(dev,win,9)==S_OK);
    DIPROPDWORD prop={{sizeof prop,sizeof prop.diph,0,DIPH_DEVICE},1};
    assert(dev->lpVtbl->SetProperty(dev,DIPROP_AUTOCENTER,&prop.diph)==S_OK);
    prop.diph.dwHow=DIPH_BYOFFSET;
    prop.dwData=5000;
    dev->lpVtbl->SetProperty(dev,DIPROP_DEADZONE,&prop.diph);
    assert(SUCCEEDED(dev->lpVtbl->Acquire(dev)));
    DWORD axes[]={0,4};
    LONG dir[]={0,0};
    DICONSTANTFORCE force={0};
    DIPERIODIC sine={0};
    DIEFFECT e={.dwSize=sizeof e,.dwFlags=0x12,.dwGain=10000,.dwTriggerButton=INFINITE,
                .cAxes=2,.rgdwAxes=axes,.rglDirection=dir,.cbTypeSpecificParams=sizeof force,
                .lpvTypeSpecificParams=&force};
    Effect *fx[2]={NULL,NULL};
    GUID classic=info->guidInstance;
    assert(virtual_guid(&classic));
    classic.Data4[7]=1;
    assert(!virtual_guid(&classic));
    state=SYSTEM_API;
    assert(effect(dev,&GUID_ConstantForce,&e,&fx[0],NULL)==E_INVALIDARG && !fx[0]);
    state=XIDI_API;
    force.lMagnitude=1;
    assert(effect(dev,&GUID_ConstantForce,&e,&fx[0],NULL)==E_INVALIDARG && !fx[0]);
    force.lMagnitude=0;
    assert(effect(dev,&GUID_ConstantForce,&e,&fx[0],NULL)==S_OK);
    assert(e.dwDuration==0 && force.lMagnitude==0);
    e.dwDuration=INFINITE;
    e.cbTypeSpecificParams=sizeof sine;
    e.lpvTypeSpecificParams=&sine;
    state=SYSTEM_API;
    assert(effect(dev,&GUID_Sine,&e,&fx[1],NULL)==E_INVALIDARG && !fx[1]);
    state=XIDI_API;
    assert(effect(dev,&GUID_Sine,&e,&fx[1],NULL)==S_OK);
    assert(sine.dwPeriod==0 && e.lpvTypeSpecificParams==&sine);
    assert(fx[0] && fx[1]);
    /* Zero intensity, no physical feedback required. */
    e.dwDuration=100000;
    e.cbTypeSpecificParams=sizeof force;
    e.lpvTypeSpecificParams=&force;
    assert(SUCCEEDED(update(fx[0],&e,0x20000141)));
    DIEFFECT duration={.dwSize=sizeof duration};
    assert(SUCCEEDED(fx[0]->lpVtbl->GetParameters(fx[0],&duration,DIEP_DURATION)));
    assert(duration.dwDuration==100000);
    e.dwDuration=50000;
    dir[0]=-100;
    for (int pass=0;pass<2;pass++) {
        state=pass?XIDI_API:SYSTEM_API;
        assert(SUCCEEDED(update(fx[0],&e,0x20000141)));
        assert(e.dwDuration==50000 && dir[0]==-100 && force.lMagnitude==0);
        assert(SUCCEEDED(fx[0]->lpVtbl->GetParameters(fx[0],&duration,DIEP_DURATION)));
        assert(duration.dwDuration==(pass?150000u:50000u));
    }
    e.cbTypeSpecificParams=sizeof sine;
    e.lpvTypeSpecificParams=&sine;
    sine.dwPeriod=50000;
    assert(SUCCEEDED(update(fx[1],&e,0x20000100)));
    /* Exercise the Windows samples without starting a non-zero effect. */
    const DWORD samples[]={9651,10000,10001,10925,14818};
    for (unsigned j=0;j<ARRAYSIZE(samples);j++) {
        sine.dwMagnitude=samples[j];
        assert(SUCCEEDED(update(fx[1],&e,DIEP_TYPESPECIFICPARAMS|DIEP_NODOWNLOAD)));
        assert(sine.dwMagnitude==samples[j] && sine.dwPeriod==50000);
        DIPERIODIC actual={0};
        DIEFFECT readback={.dwSize=sizeof readback,.cbTypeSpecificParams=sizeof actual,
                           .lpvTypeSpecificParams=&actual};
        assert(SUCCEEDED(fx[1]->lpVtbl->GetParameters(fx[1],&readback,DIEP_TYPESPECIFICPARAMS)));
        assert(actual.dwMagnitude==(samples[j]>10000?10000:samples[j]));
    }
    for (int i=0;i<2;i++) {
        fx[i]->lpVtbl->Stop(fx[i]);
        release((IUnknown *)fx[i]);
    }
    release((IUnknown *)dev);
    DestroyWindow(win);
    tested=1;
    return DIENUM_STOP;
}

int main(int argc,char **argv)
{
    assert(argc==2);
    check_impacts();
    const char *mode=argv[1];
    HMODULE mm=LoadLibraryW(L"winmm.dll");
    assert(mm);
    static unsigned char image[0x240000];
    FARPROC *iat=(FARPROC *)(image+0x2364d0);
    FARPROC caps=GetProcAddress(mm,"joyGetDevCapsA"),pos=GetProcAddress(mm,"joyGetPosEx");
    assert(caps && pos);
    iat[0]=caps; iat[1]=pos;
    iat[-1]=iat[2]=caps;
    memcpy(image+0x933e0,"\xff\x15\xd0\x64\x63\x00",6);
    memcpy(image+0x92709,"\xff\x15\xd4\x64\x63\x00",6);
    memcpy(image+0x924d3,image+0x92709,6);
    memcpy(image+0x92fda,image+0x92709,6);
    if (!strcmp(mode,"conflict")) iat[1]=caps;
    if (!strcmp(mode,"badcode")) image[0x92fda]=0;
    for (unsigned i=0;i<ARRAYSIZE(probes);i++)
        memcpy(image+probes[i].rva,probes[i].bytes,probes[i].length);
    if (!strcmp(mode,"badffb")) image[probes[3].rva]^=1;
    install_image(image,strcmp(mode,"off")!=0,0);
    if (!strcmp(mode,"off") || !strcmp(mode,"badffb")) {
        assert(state==SYSTEM_API && !xidi_create() && !GetModuleHandleA("Xidi.32.dll"));
        assert(!memcmp(image+probes[0].rva,probes[0].bytes,probes[0].length));
        assert(iat[0]==caps && iat[1]==pos);
        return 0;
    }
    logging=1;
    assert(iat[-1]==caps && iat[2]==caps);
    if (!strcmp(mode,"conflict") || !strcmp(mode,"badcode")) {
        assert(iat[0]==caps && state==SYSTEM_API && !xidi_create());
        return 0;
    }
    assert(iat[0]!=caps && iat[1]!=pos);
    for (unsigned i=0;i<ARRAYSIZE(probes);i++) {
        const Probe *probe=&probes[i];
        unsigned char *end=image+probe->rva+probe->length;
        uint32_t offset;
        memcpy(&offset,end-4,sizeof offset);
        assert(end[-6]==(unsigned char)probe->bytes[2] && end[-5]==0xe8);
        assert((uintptr_t)end+offset==(uintptr_t)probe->observer);
    }
    if (!strcmp(mode,"reentry") || !strcmp(mode,"concurrent")) {
        interrupt_load=!strcmp(mode,"reentry")?1:2;
        assert(!xidi_create() && state==SYSTEM_API && !interrupt_load);
        return 0;
    }
    if (!strcmp(mode,"di")) assert(xidi_create());
    JOYINFOEX joy={.dwSize=sizeof joy,.dwFlags=0x83};
    JOYCAPSA info={0};
    Caps c=(Caps)(void *)iat[0];
    Pos p=(Pos)(void *)iat[1];
    if (!strcmp(mode,"caps")) c(0,&info,sizeof info);
    MMRESULT r=p(0,&joy);
    MMRESULT rc=c(0,&info,sizeof info);
    TfCreate di=xidi_create();
    if (!strcmp(mode,"fallback")) {
        assert(!di && state==SYSTEM_API);
        assert(r==original.pos(0,&joy) && rc==original.caps(0,&info,sizeof info));
    } else {
        assert(di && state==XIDI_API);
        void *out=NULL;
        HRESULT hr=di(GetModuleHandleA(NULL),0x500,&out,NULL);
        printf("DirectInput 5 hr=%08lx out=%p\n",(DWORD)hr,out);
        assert(hr==S_OK && out);
        if (strcmp(mode,"real")) assert(joy.dwXpos==1234 && !r && !rc && out==(void *)42);
        else {
            assert(((IDirectInputA *)out)->lpVtbl->EnumDevices(out,4,inspect,out,1)==S_OK);
            assert(tested);
            release((IUnknown *)out);
        }
    }
    puts("A2 PASS");
    return 0;
}
