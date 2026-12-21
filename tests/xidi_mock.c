#include <windows.h>
#include <mmsystem.h>
__declspec(dllexport) HRESULT WINAPI dinput_DirectInputCreateA(HINSTANCE h,DWORD v,void **out,void *outer)
{
    if (!h || v!=0x500 || outer) return E_FAIL;
    *out=(void *)42;
    return S_OK;
}
__declspec(dllexport) MMRESULT WINAPI winmm_joyGetDevCapsA(UINT_PTR id,LPJOYCAPSA c,UINT n)
{
    return id || !c || n!=sizeof *c ? MMSYSERR_INVALPARAM : 0;
}
#ifndef INCOMPLETE
__declspec(dllexport) MMRESULT WINAPI winmm_joyGetPosEx(UINT id,LPJOYINFOEX p)
{
    if (id || p->dwSize!=52 || p->dwFlags!=0x83) return MMSYSERR_INVALPARAM;
    p->dwXpos=1234;
    return 0;
}
#endif
