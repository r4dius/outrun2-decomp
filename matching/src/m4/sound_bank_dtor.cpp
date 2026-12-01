// Sound bank constructor and destructor.
#include "matching.h"
#include "win32_min.h"
#include <new>

struct Unknown_412450
{
    virtual long __stdcall QueryInterface(void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct Deletable_412450
{
    virtual void *Destroy(unsigned int);
};

struct Voice_412450
{
    IDirectSoundBuffer *buffer;
    Unknown_412450 *buffer3d;
    char pad8[0x40];
};

struct Sound_4124e0
{
    HRESULT FUN_4124e0(IDirectSoundBuffer *pDSB, BOOL repeat);
};

struct SoundBank;
long FUN_412880(SoundBank *bank, int index);

struct C_625d40
{
    C_625d40(IDirectSoundBuffer **buffers, unsigned long bufferSize, unsigned long count, Deletable_412450 *waveFile, unsigned long flags);
    virtual ~C_625d40();

protected:
    __forceinline C_625d40(IDirectSoundBuffer **buffers, unsigned long bufferSize, Deletable_412450 *waveFile, unsigned long flags)
    {
        Init(buffers, bufferSize, 1, waveFile, flags);
    }
    __forceinline void Init(IDirectSoundBuffer **buffers, unsigned long bufferSize, unsigned long count, Deletable_412450 *waveFile, unsigned long flags);

public:
    Voice_412450 *voices;
    unsigned long f8;
    Deletable_412450 *owner;
    unsigned int voiceCount;
    unsigned long flags;
    int last;
    int playing;
};

__forceinline void C_625d40::Init(IDirectSoundBuffer **buffers, unsigned long bufferSize, unsigned long count, Deletable_412450 *waveFile, unsigned long creationFlags)
{
    if (count > 0)
    {
        voices = new Voice_412450[count];
        if (voices)
        {
            for (unsigned long i = 0; i < count; i++)
            {
                voices[i].buffer = buffers[i];
                voices[i].buffer3d = 0;
            }
            f8 = bufferSize;
            voiceCount = count;
            owner = waveFile;
            flags = creationFlags;
            ((Sound_4124e0 *)this)->FUN_4124e0(voices[0].buffer, 0);
        }
        last = 0;
        playing = 0;
    }
}

C_625d40::C_625d40(IDirectSoundBuffer **buffers, unsigned long bufferSize, unsigned long count, Deletable_412450 *waveFile, unsigned long creationFlags)
{
    Init(buffers, bufferSize, count, waveFile, creationFlags);
}

void *matching_new_4123b0(void *p, IDirectSoundBuffer **b, unsigned long size, unsigned long n, Deletable_412450 *w, unsigned long f)
{
    return new (p) C_625d40(b, size, n, w, f);
}

struct C_625d3c : C_625d40
{
    C_625d3c(IDirectSoundBuffer *buffer, unsigned long bufferSize, Deletable_412450 *waveFile, unsigned long flags, unsigned long notifySize);
    virtual ~C_625d3c();

    unsigned long f20;
    unsigned long f24;
    unsigned long notifySize;
    unsigned long f2c;
    int f30;
    unsigned long nextWrite;
};

C_625d3c::C_625d3c(IDirectSoundBuffer *buffer, unsigned long bufferSize, Deletable_412450 *waveFile, unsigned long flags, unsigned long size)
    : C_625d40(&buffer, bufferSize, waveFile, flags)
{
    f20 = 0;
    f24 = 0;
    f2c = 0;
    f30 = 0;
    notifySize = size;
    nextWrite = size;
}

void *matching_new_412ce0(void *p, IDirectSoundBuffer *b, unsigned long size, Deletable_412450 *w, unsigned long f, unsigned long n)
{
    return new (p) C_625d3c(b, size, w, f, n);
}

C_625d40::~C_625d40()
{
    FUN_412880((SoundBank *)this, -1);
    for (unsigned int i = 0; i < voiceCount; i++)
    {
        if (voices[i].buffer)
        {
            voices[i].buffer->Release();
            voices[i].buffer = 0;
        }
        if (voices[i].buffer3d)
        {
            voices[i].buffer3d->Release();
            voices[i].buffer3d = 0;
        }
    }
    delete[] voices;
    voices = 0;
    if (owner)
        owner->Destroy(1);
    owner = 0;
}
