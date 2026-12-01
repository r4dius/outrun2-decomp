// flags: /O2 /Ob1 /GL /Gy
#include "matching.h"
// Sound buffer play, stop, fill and fade lists (x87 code).
#include "win32_min.h"
#include <string.h>

extern "C" __declspec(dllimport) int __stdcall QueryPerformanceCounter(__int64 *);
extern "C" __declspec(dllimport) void __stdcall Sleep(DWORD);

struct WaveFormat_4124e0
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
};

struct WaveFile_4124e0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual HRESULT Read(unsigned char *buffer, DWORD size, DWORD *read);
    virtual void v5();
    virtual DWORD GetSize();
    virtual HRESULT ResetFile();

    WaveFormat_4124e0 *m_pwfx;
};

struct Voice_4124e0
{
    IDirectSoundBuffer *buffer;
    char pad4[0x34];
    float x;
    float y;
    LONG volume;
    float start;
};

struct Fader_4122e0
{
    int pad0;
    Voice_4124e0 *fadeIn[0x20];
    Voice_4124e0 *fadeOut[0x20];
    int fadeInCount;
    int fadeOutCount;
    int pad10c;
    double tickScale;
    bool streamCheck;
};
extern Fader_4122e0 *g_74358c_f;

HRESULT FUN_412690(IDirectSoundBuffer *pDSB, BOOL *pbWasRestored);

struct Sound_4124e0
{
    int vptr;
    Voice_4124e0 *voices;
    DWORD bufferSize;
    WaveFile_4124e0 *waveFile;
    DWORD count;
    DWORD flags;
    int last;
    int playing;

    HRESULT FUN_4124e0(IDirectSoundBuffer *pDSB, BOOL repeat);
    HRESULT FUN_412770(DWORD playFlags, LONG volume, LONG frequency, LONG pan, float x, float y);
    HRESULT FUN_4129c0(int index);
};

HRESULT FUN_4122e0(Fader_4122e0 *f, Voice_4124e0 *v)
{
    __int64 now;
    if (f->fadeInCount >= 0x20)
        return 0x80004005;
    f->fadeIn[f->fadeInCount] = v;
    QueryPerformanceCounter(&now);
    f->fadeIn[f->fadeInCount]->start = (float)((double)now * f->tickScale * 1000.0);
    f->fadeInCount++;
    return 0;
}

HRESULT FUN_412340(Fader_4122e0 *f, Voice_4124e0 *v)
{
    __int64 now;
    if (f->fadeOutCount >= 0x20)
        return 0x80004005;
    f->fadeOut[f->fadeOutCount] = v;
    QueryPerformanceCounter(&now);
    f->fadeOut[f->fadeOutCount]->start = (float)((double)now * f->tickScale * 1000.0);
    f->fadeOut[f->fadeOutCount]->buffer->GetVolume(&f->fadeOut[f->fadeOutCount]->volume);
    f->fadeOutCount++;
    return 0;
}

void FUN_412120(Fader_4122e0 *f)
{
    LONG volume;
    __int64 now;
    QueryPerformanceCounter(&now);
    float t = (float)((double)now * f->tickScale * 1000.0);
    for (int i = 0; i < f->fadeInCount; i++)
    {
        float elapsed = t - f->fadeIn[i]->start;
        if (elapsed > f->fadeIn[i]->x)
        {
            f->fadeInCount--;
            if (i < f->fadeInCount)
                f->fadeIn[i] = f->fadeIn[f->fadeInCount];
            f->fadeIn[f->fadeInCount] = 0;
            i--;
        }
        else
        {
            float ratio = (f->fadeIn[i]->x - elapsed) / f->fadeIn[i]->x;
            f->fadeIn[i]->buffer->GetVolume(&volume);
            f->fadeIn[i]->buffer->SetVolume((LONG)((float)(volume + 10000) * ratio - 10000.0f));
        }
    }
    volume = -10000;
    for (int i = 0; i < f->fadeOutCount; i++)
    {
        float elapsed = t - f->fadeOut[i]->start;
        if (elapsed > f->fadeOut[i]->y)
        {
            f->fadeOut[i]->buffer->Stop();
            f->fadeOut[i]->buffer->SetCurrentPosition(0);
            f->fadeOutCount--;
            if (i < f->fadeOutCount)
                f->fadeOut[i] = f->fadeOut[f->fadeOutCount];
            f->fadeOut[f->fadeOutCount] = 0;
            i--;
        }
        else
        {
            float ratio = elapsed / f->fadeOut[i]->y;
            LONG start = f->fadeOut[i]->volume;
            f->fadeOut[i]->buffer->SetVolume((LONG)(ratio * (volume - start) + start));
        }
    }
}

int FUN_412700(Sound_4124e0 *s)
{
    DWORD i;
    if (!s->voices)
        return 0;
    for (i = 0; i < s->count; i++)
    {
        if (s->voices[i].buffer)
        {
            DWORD status = 0;
            s->voices[i].buffer->GetStatus(&status);
            if (!(status & 1))
                break;
        }
    }
    if (i != s->count)
    {
        s->last = i;
        return i;
    }
    return -1;
}

HRESULT Sound_4124e0::FUN_4124e0(IDirectSoundBuffer *pDSB, BOOL repeat)
{
    HRESULT hr;
    void *locked = 0;
    DWORD lockedSize = 0;
    DWORD read = 0;
    if (!pDSB)
        return 0x800401f0;
    DWORD status;
    if ((hr = pDSB->GetStatus(&status)) < 0)
        return hr;
    if (status & 2)
    {
        do
        {
            hr = pDSB->Restore();
            if (hr == (HRESULT)0x88780096)
                Sleep(10);
        } while ((hr = pDSB->Restore()) == (HRESULT)0x88780096);
    }
    if ((hr = pDSB->Lock(0, bufferSize, &locked, &lockedSize, 0, 0, 0)) < 0)
        return hr;
    waveFile->ResetFile();
    if ((hr = waveFile->Read((unsigned char *)locked, lockedSize, &read)) < 0)
        return hr;
    if (read == 0)
    {
        memset(locked, (unsigned char)(waveFile->m_pwfx->wBitsPerSample == 8 ? 128 : 0), lockedSize);
    }
    else if (read < lockedSize)
    {
        if (repeat)
        {
            DWORD soFar = read;
            while (soFar < lockedSize)
            {
                if ((hr = waveFile->ResetFile()) < 0)
                    return hr;
                hr = waveFile->Read((unsigned char *)locked + soFar, lockedSize - soFar, &read);
                if (hr < 0)
                    return hr;
                soFar += read;
            }
        }
        else
        {
            memset((unsigned char *)locked + read, (unsigned char)(waveFile->m_pwfx->wBitsPerSample == 8 ? 128 : 0),
                   lockedSize - read);
        }
    }
    pDSB->Unlock(locked, lockedSize, 0, 0);
    return 0;
}

HRESULT Sound_4124e0::FUN_412770(DWORD playFlags, LONG volume, LONG frequency, LONG pan, float x, float y)
{
    HRESULT hr;
    BOOL restored;
    if (!voices)
        return 0x800401f0;
    int index = FUN_412700(this);
    if (index == -1)
        return index;
    IDirectSoundBuffer *b = voices[index].buffer;
    voices[index].x = x;
    voices[index].y = y;
    voices[index].volume = volume;
    if (x > 0.0f)
    {
        volume = -10000;
        FUN_4122e0(g_74358c_f, &voices[index]);
    }
    if (!b)
        return 0x80004005;
    if ((hr = FUN_412690(b, &restored)) < 0)
        return hr;
    if (restored)
    {
        if ((hr = FUN_4124e0(b, 0)) < 0)
            return hr;
    }
    if (flags & 0x80)
        b->SetVolume(volume);
    if (frequency != -1 && (flags & 0x20))
        b->SetFrequency(frequency);
    if (flags & 0x40)
        b->SetPan(pan);
    b->Play(0, 0, playFlags);
    playing++;
    return index;
}

// NONMATCHING: EXE puts the voice offset first in the fade-out address
HRESULT Sound_4124e0::FUN_4129c0(int index)
{
    Sound_4124e0 *s = this;
    HRESULT hr;
    if (!s->voices)
        return 0x800401f0;
    hr = 0;
    if (index >= 0)
    {
        if (s->voices[index].y > 0.0f)
        {
            FUN_412340(g_74358c_f, &s->voices[index]);
        }
        else
        {
            hr = s->voices[index].buffer->Stop();
            s->voices[index].buffer->SetCurrentPosition(0);
        }
        s->playing--;
        return hr;
    }
    for (DWORD i = 0; i < s->count; i++)
    {
        DWORD status;
        s->voices[i].buffer->GetStatus(&status);
        if (status & 1)
        {
            if (s->voices[index].y > 0.0f)
                FUN_412340(g_74358c_f, &s->voices[i]);
            else
            {
                hr |= s->voices[i].buffer->Stop();
                s->voices[i].buffer->SetCurrentPosition(0);
            }
            s->playing--;
        }
    }
    return hr;
}

struct Stream_412d90 : Sound_4124e0
{
    DWORD lastPlayPos;
    DWORD playProgress;
    DWORD notifySize;
    DWORD nextWriteOffset;
    BOOL fillWithSilence;
    DWORD checkOffset;

    HRESULT FUN_412fe0(BOOL looped);
};

HRESULT __stdcall FUN_412d90(Stream_412d90 *s, BOOL looped)
{
    HRESULT hr;
    DWORD playPos;
    DWORD written;
    void *locked = 0;
    void *locked2 = 0;
    DWORD lockedSize;
    DWORD lockedSize2;
    if (!s->voices || !s->waveFile)
        return 0x800401f0;
    BOOL restored;
    if ((hr = FUN_412690(s->voices[0].buffer, &restored)) < 0)
        return hr;
    if (restored)
    {
        if ((hr = s->FUN_4124e0(s->voices[0].buffer, 0)) < 0)
            return hr;
        return 0;
    }
    if ((hr = s->voices[0].buffer->Lock(s->nextWriteOffset, s->notifySize, &locked, &lockedSize, &locked2, &lockedSize2, 0)) < 0)
        return hr;
    if (locked2)
        return 0x8000ffff;
    if (!s->fillWithSilence)
    {
        if ((hr = s->waveFile->Read((unsigned char *)locked, lockedSize, &written)) < 0)
            return hr;
    }
    else
    {
        memset(locked, (unsigned char)(s->waveFile->m_pwfx->wBitsPerSample == 8 ? 128 : 0), lockedSize);
        written = lockedSize;
    }
    if (written < lockedSize)
    {
        if (!looped)
        {
            memset((unsigned char *)locked + written, (unsigned char)(s->waveFile->m_pwfx->wBitsPerSample == 8 ? 128 : 0),
                   lockedSize - written);
            s->fillWithSilence = 1;
        }
        else
        {
            DWORD soFar = written;
            while (soFar < lockedSize)
            {
                if ((hr = s->waveFile->ResetFile()) < 0)
                    return hr;
                hr = s->waveFile->Read((unsigned char *)locked + soFar, lockedSize - soFar, &written);
                if (hr < 0)
                    return hr;
                soFar += written;
            }
        }
    }
    s->voices[0].buffer->Unlock(locked, lockedSize, 0, 0);
    if ((hr = s->voices[0].buffer->GetCurrentPosition(&playPos, 0)) < 0)
        return hr;
    DWORD delta;
    if (playPos < s->lastPlayPos)
        delta = s->bufferSize - s->lastPlayPos + playPos;
    else
        delta = playPos - s->lastPlayPos;
    s->playProgress += delta;
    s->lastPlayPos = playPos;
    if (s->fillWithSilence)
    {
        if (s->playProgress >= s->waveFile->GetSize())
            s->voices[0].buffer->Stop();
    }
    s->nextWriteOffset += lockedSize;
    s->nextWriteOffset %= s->bufferSize;
    return 0;
}

HRESULT Stream_412d90::FUN_412fe0(BOOL looped)
{
    DWORD playPos;
    voices[0].buffer->GetCurrentPosition(&playPos, 0);
    if (g_74358c_f->streamCheck)
    {
        int low = checkOffset - notifySize * 2;
        if (low < 0)
            low += waveFile->GetSize();
        if (playPos < (DWORD)low || playPos > checkOffset)
            return 0x80004005;
    }
    if ((playPos > checkOffset && checkOffset != 0) || (playPos < notifySize && checkOffset == 0))
    {
        FUN_412d90(this, looped);
        checkOffset = (checkOffset + notifySize) % bufferSize;
    }
    return 0;
}
