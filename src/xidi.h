#ifndef TF_XIDI_H
#define TF_XIDI_H
#include <windows.h>
typedef HRESULT (WINAPI *TfCreate)(HINSTANCE,DWORD,LPVOID *,LPVOID);
void xidi_install(int log);
TfCreate xidi_create(void);
int xidi_ffb_install(unsigned char *image);
int xidi_active(void);
#endif
