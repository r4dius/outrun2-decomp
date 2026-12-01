#ifndef OR2_WIN32_MIN_H
#define OR2_WIN32_MIN_H

typedef unsigned long DWORD;
typedef long HRESULT;
typedef long LONG;
typedef unsigned int UINT;
typedef int BOOL;

#define DSBSTATUS_PLAYING 0x00000001
#define CO_E_NOTINITIALIZED ((HRESULT)0x800401F0L)

struct IDirectSoundBuffer
{
    virtual HRESULT __stdcall QueryInterface(void *, void **) = 0;
    virtual DWORD __stdcall AddRef() = 0;
    virtual DWORD __stdcall Release() = 0;
    virtual HRESULT __stdcall GetCaps(void *) = 0;
    virtual HRESULT __stdcall GetCurrentPosition(DWORD *, DWORD *) = 0;
    virtual HRESULT __stdcall GetFormat(void *, DWORD, DWORD *) = 0;
    virtual HRESULT __stdcall GetVolume(LONG *) = 0;
    virtual HRESULT __stdcall GetPan(LONG *) = 0;
    virtual HRESULT __stdcall GetFrequency(DWORD *) = 0;
    virtual HRESULT __stdcall GetStatus(DWORD *) = 0;
    virtual HRESULT __stdcall Initialize(void *, const void *) = 0;
    virtual HRESULT __stdcall Lock(DWORD, DWORD, void **, DWORD *, void **, DWORD *, DWORD) = 0;
    virtual HRESULT __stdcall Play(DWORD, DWORD, DWORD) = 0;
    virtual HRESULT __stdcall SetCurrentPosition(DWORD) = 0;
    virtual HRESULT __stdcall SetFormat(const void *) = 0;
    virtual HRESULT __stdcall SetVolume(LONG) = 0;
    virtual HRESULT __stdcall SetPan(LONG) = 0;
    virtual HRESULT __stdcall SetFrequency(DWORD) = 0;
    virtual HRESULT __stdcall Stop() = 0;
    virtual HRESULT __stdcall Unlock(void *, DWORD, void *, DWORD) = 0;
    virtual HRESULT __stdcall Restore() = 0;
};

#endif
