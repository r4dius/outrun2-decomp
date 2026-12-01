// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Compressed stream reader constructor.
#include "matching.h"
#include <new>

#pragma pack(push, 1)
struct WaveFormat_4138b0
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned long nSamplesPerSec;
    unsigned long nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
};
#pragma pack(pop)

struct Base_625cf4
{
    virtual ~Base_625cf4()
    {
    }
};

struct Stream_4138b0 : Base_625cf4
{
    Stream_4138b0();
    virtual ~Stream_4138b0();

    WaveFormat_4138b0 *format;
    unsigned long size;
    void *file;
    char pad10[0x2d0];
};

Stream_4138b0::Stream_4138b0()
{
    file = 0;
    format = new WaveFormat_4138b0;
    size = 0;
}

void *matching_new_4138b0(void *p)
{
    return new (p) Stream_4138b0;
}

void FUN_549a60(void *vf);

// NONMATCHING: the EXE passes this on the stack (ret 4) from the scalar deleting destructor
Stream_4138b0::~Stream_4138b0()
{
    delete format;
    format = 0;
    FUN_549a60(pad10);
}

typedef void *HMMIO_413120;

struct ChunkInfo_413120
{
    unsigned long ckid;
    unsigned long cksize;
    unsigned long fccType;
    unsigned long dwDataOffset;
    unsigned long dwFlags;
};

struct WaveFile_413120 : Base_625cf4
{
    virtual void v1();
    virtual void v2();
    virtual void v3();
    long FUN_4135c0();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual ~WaveFile_413120();

    void *m_pwfx;
    unsigned long m_dwSize;
    HMMIO_413120 m_hmmio;
    ChunkInfo_413120 m_ck;
    ChunkInfo_413120 m_ckRiff;
    char m_mmioinfoOut[0x48];
    unsigned long m_dwFlags;
    int m_bIsReadingFromMemory;
};

// Destructor of the wave file reader; lives here because it needs /EHsc.
// NONMATCHING: the EXE passes this on the stack (ret 4) from the scalar deleting destructor
WaveFile_413120::~WaveFile_413120()
{
    FUN_4135c0();
    if (!m_bIsReadingFromMemory)
    {
        delete[] (char *)m_pwfx;
        m_pwfx = 0;
    }
}
