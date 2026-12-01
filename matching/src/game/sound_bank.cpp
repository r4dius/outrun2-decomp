// flags: /O2 /Ob1 /GL /Gy
#include "win32_min.h"

struct SoundVoice
{
    IDirectSoundBuffer *buffer;
    char pad[0x44];
};

struct SoundBank
{
    int unk0;
    SoundVoice *voices;
    int unk8;
    int unkC;
    UINT voiceCount;
    int unk14;
    int unk18;
    int playingCount;
};

HRESULT FUN_412880(SoundBank *bank, int index)
{
    if (bank->voices == 0)
        return CO_E_NOTINITIALIZED;
    HRESULT hr = 0;
    if (index >= 0)
    {
        DWORD status;
        bank->voices[index].buffer->GetStatus(&status);
        if (status & DSBSTATUS_PLAYING)
        {
            hr = bank->voices[index].buffer->Stop();
            bank->voices[index].buffer->SetCurrentPosition(0);
            bank->playingCount--;
        }
        return hr;
    }
    for (UINT i = 0; i < bank->voiceCount; i++)
    {
        DWORD status;
        bank->voices[i].buffer->GetStatus(&status);
        if (status & DSBSTATUS_PLAYING)
        {
            hr |= bank->voices[i].buffer->Stop();
            bank->voices[i].buffer->SetCurrentPosition(0);
            bank->playingCount--;
        }
    }
    return hr;
}

#define DSBSTATUS_BUFFERLOST 0x00000002
#define DSERR_BUFFERLOST ((HRESULT)0x88780096L)
#define S_OK ((HRESULT)0L)
#define S_FALSE ((HRESULT)1L)

extern "C" __declspec(dllimport) void __stdcall Sleep(DWORD);

// CSound::RestoreBuffer from the DirectX SDK sample framework (dsutil.cpp).
HRESULT FUN_412690(IDirectSoundBuffer *pDSB, BOOL *pbWasRestored)
{
    HRESULT hr;

    if (pDSB == 0)
        return CO_E_NOTINITIALIZED;
    if (pbWasRestored)
        *pbWasRestored = 0;

    DWORD dwStatus;
    if ((hr = pDSB->GetStatus(&dwStatus)) < 0)
        return hr;

    if (dwStatus & DSBSTATUS_BUFFERLOST)
    {
        do
        {
            hr = pDSB->Restore();
            if (hr == DSERR_BUFFERLOST)
                Sleep(10);
        } while ((hr = pDSB->Restore()) == DSERR_BUFFERLOST);

        if (pbWasRestored != 0)
            *pbWasRestored = 1;

        return S_OK;
    }
    else
    {
        return S_FALSE;
    }
}
