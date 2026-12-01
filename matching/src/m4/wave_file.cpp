// flags: /O2 /Ob1 /GL /Gy
// RIFF wave file reader and writer over the multimedia I/O API.
#include "matching.h"
#include <new>
#include <string.h>

typedef void *HMMIO_413120;

struct ChunkInfo_413120
{
    unsigned long ckid;
    unsigned long cksize;
    unsigned long fccType;
    unsigned long dwDataOffset;
    unsigned long dwFlags;
};

#pragma pack(push, 1)
struct WaveFormat_413120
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

struct PcmFormat_413120
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned long nSamplesPerSec;
    unsigned long nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
};

extern "C" __declspec(dllimport) HMMIO_413120 __stdcall mmioOpenA(char *, void *, unsigned long);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioClose(HMMIO_413120, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioDescend(HMMIO_413120, ChunkInfo_413120 *, const ChunkInfo_413120 *, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioAscend(HMMIO_413120, ChunkInfo_413120 *, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioCreateChunk(HMMIO_413120, ChunkInfo_413120 *, unsigned int);
extern "C" __declspec(dllimport) long __stdcall mmioRead(HMMIO_413120, char *, long);
extern "C" __declspec(dllimport) long __stdcall mmioWrite(HMMIO_413120, const char *, long);

struct MmioInfo_413120
{
    unsigned long dwFlags;
    unsigned long fccIOProc;
    void *pIOProc;
    unsigned int wErrorRet;
    void *htask;
    long cchBuffer;
    char *pchBuffer;
    char *pchNext;
    char *pchEndRead;
    char *pchEndWrite;
    long lBufOffset;
    long lDiskOffset;
    unsigned long adwInfo[3];
    unsigned long dwReserved1;
    unsigned long dwReserved2;
    HMMIO_413120 hmmio;
};

extern "C" __declspec(dllimport) unsigned int __stdcall mmioGetInfo(HMMIO_413120, MmioInfo_413120 *, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioSetInfo(HMMIO_413120, const MmioInfo_413120 *, unsigned int);
extern "C" __declspec(dllimport) unsigned int __stdcall mmioAdvance(HMMIO_413120, MmioInfo_413120 *, unsigned int);
extern "C" __declspec(dllimport) long __stdcall mmioSeek(HMMIO_413120, long, int);

#define FOURCC_413120(a, b, c, d) \
    ((unsigned long)(unsigned char)(a) | ((unsigned long)(unsigned char)(b) << 8) | \
     ((unsigned long)(unsigned char)(c) << 16) | ((unsigned long)(unsigned char)(d) << 24))

struct WaveFile_413120
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual long Read(unsigned char *pBuffer, unsigned long dwSizeToRead, unsigned long *pdwSizeRead);
    virtual void v5();
    virtual void v6();
    virtual long ResetFile();

    WaveFormat_413120 *m_pwfx;
    unsigned long m_dwSize;
    HMMIO_413120 m_hmmio;
    ChunkInfo_413120 m_ck;
    ChunkInfo_413120 m_ckRiff;
    MmioInfo_413120 m_mmioinfoOut;
    unsigned long m_dwFlags;
    int m_bIsReadingFromMemory;
    unsigned char *m_pbData;
    unsigned char *m_pbDataCur;
    unsigned long m_ulDataSize;
    char *m_pResourceBuffer;

    WaveFile_413120();
    long FUN_413120(char *name, WaveFormat_413120 *pwfx, unsigned long flags);
    long FUN_413240();
    long FUN_4136e0(WaveFormat_413120 *pwfxDest);
    long FUN_4135c0();
};

long WaveFile_413120::FUN_413240()
{
    ChunkInfo_413120 ckIn;
    PcmFormat_413120 pcmWaveFormat;
    m_pwfx = 0;
    if (mmioDescend(m_hmmio, &m_ckRiff, 0, 0) != 0)
        return 0x80004005;
    if (m_ckRiff.ckid != FOURCC_413120('R', 'I', 'F', 'F') || m_ckRiff.fccType != FOURCC_413120('W', 'A', 'V', 'E'))
        return 0x80004005;
    ckIn.ckid = FOURCC_413120('f', 'm', 't', ' ');
    if (mmioDescend(m_hmmio, &ckIn, &m_ckRiff, 0x10) != 0)
        return 0x80004005;
    if (ckIn.cksize < sizeof(PcmFormat_413120))
        return 0x80004005;
    if (mmioRead(m_hmmio, (char *)&pcmWaveFormat, sizeof(pcmWaveFormat)) != sizeof(pcmWaveFormat))
        return 0x80004005;
    if (pcmWaveFormat.wFormatTag == 1)
    {
        m_pwfx = (WaveFormat_413120 *)new char[sizeof(WaveFormat_413120)];
        if (!m_pwfx)
            return 0x80004005;
        memcpy(m_pwfx, &pcmWaveFormat, sizeof(pcmWaveFormat));
        m_pwfx->cbSize = 0;
    }
    else
    {
        unsigned short cbExtraBytes = 0;
        if (mmioRead(m_hmmio, (char *)&cbExtraBytes, sizeof(unsigned short)) != sizeof(unsigned short))
            return 0x80004005;
        m_pwfx = (WaveFormat_413120 *)new char[sizeof(WaveFormat_413120) + cbExtraBytes];
        if (!m_pwfx)
            return 0x80004005;
        memcpy(m_pwfx, &pcmWaveFormat, sizeof(pcmWaveFormat));
        m_pwfx->cbSize = cbExtraBytes;
        if (mmioRead(m_hmmio, (char *)&m_pwfx->cbSize + sizeof(unsigned short), cbExtraBytes) != cbExtraBytes)
        {
            delete m_pwfx;
            m_pwfx = 0;
            return 0x80004005;
        }
    }
    if (mmioAscend(m_hmmio, &ckIn, 0) != 0)
    {
        delete m_pwfx;
        m_pwfx = 0;
        return 0x80004005;
    }
    return 0;
}

long WaveFile_413120::FUN_4136e0(WaveFormat_413120 *pwfxDest)
{
    unsigned long dwFactChunk;
    ChunkInfo_413120 ckOut1;
    dwFactChunk = (unsigned long)-1;
    m_ckRiff.fccType = FOURCC_413120('W', 'A', 'V', 'E');
    m_ckRiff.cksize = 0;
    if (mmioCreateChunk(m_hmmio, &m_ckRiff, 0x20) != 0)
        return 0x80004005;
    m_ck.ckid = FOURCC_413120('f', 'm', 't', ' ');
    m_ck.cksize = sizeof(PcmFormat_413120);
    if (mmioCreateChunk(m_hmmio, &m_ck, 0) != 0)
        return 0x80004005;
    if (pwfxDest->wFormatTag == 1)
    {
        if (mmioWrite(m_hmmio, (const char *)pwfxDest, sizeof(PcmFormat_413120)) != sizeof(PcmFormat_413120))
            return 0x80004005;
    }
    else
    {
        if ((unsigned int)mmioWrite(m_hmmio, (const char *)pwfxDest, sizeof(*pwfxDest) + pwfxDest->cbSize) !=
            sizeof(*pwfxDest) + pwfxDest->cbSize)
            return 0x80004005;
    }
    if (mmioAscend(m_hmmio, &m_ck, 0) != 0)
        return 0x80004005;
    ckOut1.ckid = FOURCC_413120('f', 'a', 'c', 't');
    ckOut1.cksize = 0;
    if (mmioCreateChunk(m_hmmio, &ckOut1, 0) != 0)
        return 0x80004005;
    if (mmioWrite(m_hmmio, (const char *)&dwFactChunk, sizeof(dwFactChunk)) != sizeof(dwFactChunk))
        return 0x80004005;
    if (mmioAscend(m_hmmio, &ckOut1, 0) != 0)
        return 0x80004005;
    return 0;
}

long WaveFile_413120::FUN_413120(char *name, WaveFormat_413120 *pwfx, unsigned long flags)
{
    long hr;
    m_dwFlags = flags;
    m_bIsReadingFromMemory = 0;
    if (m_dwFlags == 1)
    {
        if (!name)
            return 0x80070057;
        delete[] (char *)m_pwfx;
        m_pwfx = 0;
        m_hmmio = mmioOpenA(name, 0, 0x10000);
        if ((hr = FUN_413240()) < 0)
        {
            mmioClose(m_hmmio, 0);
            return hr;
        }
        if ((hr = ResetFile()) < 0)
            return hr;
        m_dwSize = m_ck.cksize;
    }
    else
    {
        m_hmmio = mmioOpenA(name, 0, 0x11002);
        if (!m_hmmio)
            return 0x80004005;
        if ((hr = FUN_4136e0(pwfx)) < 0)
        {
            mmioClose(m_hmmio, 0);
            return hr;
        }
        if ((hr = ResetFile()) < 0)
            return hr;
    }
    return hr;
}
KEEP_METHOD(long, WaveFile_413120, FUN_413120, (char *, WaveFormat_413120 *, unsigned long))

WaveFile_413120::WaveFile_413120()
{
    m_pwfx = 0;
    m_hmmio = 0;
    m_pResourceBuffer = 0;
    m_dwSize = 0;
    m_bIsReadingFromMemory = 0;
}

void *matching_new_413070(void *p)
{
    return new (p) WaveFile_413120;
}

long WaveFile_413120::Read(unsigned char *pBuffer, unsigned long dwSizeToRead, unsigned long *pdwSizeRead)
{
    if (m_bIsReadingFromMemory)
    {
        if (m_pbDataCur == 0)
            return 0x800401f0;
        if (pdwSizeRead != 0)
            *pdwSizeRead = 0;
        if (m_pbDataCur + dwSizeToRead > m_pbData + m_ulDataSize)
            dwSizeToRead = m_ulDataSize - (unsigned long)(m_pbDataCur - m_pbData);
        memcpy(pBuffer, m_pbDataCur, dwSizeToRead);
        if (pdwSizeRead != 0)
            *pdwSizeRead = dwSizeToRead;
        return 0;
    }
    else
    {
        MmioInfo_413120 mmioinfoIn;
        if (m_hmmio == 0)
            return 0x800401f0;
        if (pBuffer == 0 || pdwSizeRead == 0)
            return 0x80070057;
        if (pdwSizeRead != 0)
            *pdwSizeRead = 0;
        if (0 != mmioGetInfo(m_hmmio, &mmioinfoIn, 0))
            return 0x80004005;
        unsigned int cbDataIn = dwSizeToRead;
        if (cbDataIn > m_ck.cksize)
            cbDataIn = m_ck.cksize;
        m_ck.cksize -= cbDataIn;
        for (unsigned long cT = 0; cT < cbDataIn; cT++)
        {
            if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead)
            {
                if (0 != mmioAdvance(m_hmmio, &mmioinfoIn, 0))
                    return 0x80004005;
                if (mmioinfoIn.pchNext == mmioinfoIn.pchEndRead)
                    return 0x80004005;
            }
            *(pBuffer + cT) = *(unsigned char *)mmioinfoIn.pchNext;
            mmioinfoIn.pchNext++;
        }
        if (0 != mmioSetInfo(m_hmmio, &mmioinfoIn, 0))
            return 0x80004005;
        if (pdwSizeRead != 0)
            *pdwSizeRead = cbDataIn;
        return 0;
    }
}

long WaveFile_413120::FUN_4135c0()
{
    if (m_dwFlags == 1)
    {
        mmioClose(m_hmmio, 0);
        m_hmmio = 0;
        delete[] m_pResourceBuffer;
        m_pResourceBuffer = 0;
    }
    else
    {
        m_mmioinfoOut.dwFlags |= 0x10000000;
        if (m_hmmio == 0)
            return 0x800401f0;
        if (0 != mmioSetInfo(m_hmmio, &m_mmioinfoOut, 0))
            return 0x80004005;
        if (0 != mmioAscend(m_hmmio, &m_ck, 0))
            return 0x80004005;
        if (0 != mmioAscend(m_hmmio, &m_ckRiff, 0))
            return 0x80004005;
        mmioSeek(m_hmmio, 0, 0);
        if (0 != (int)mmioDescend(m_hmmio, &m_ckRiff, 0, 0))
            return 0x80004005;
        m_ck.ckid = FOURCC_413120('f', 'a', 'c', 't');
        if (0 == mmioDescend(m_hmmio, &m_ck, &m_ckRiff, 0x10))
        {
            unsigned long dwSamples = 0;
            mmioWrite(m_hmmio, (char *)&dwSamples, sizeof(unsigned long));
            mmioAscend(m_hmmio, &m_ck, 0);
        }
        if (0 != mmioAscend(m_hmmio, &m_ckRiff, 0))
            return 0x80004005;
        mmioClose(m_hmmio, 0);
        m_hmmio = 0;
    }
    return 0;
}
KEEP_METHOD(long, WaveFile_413120, FUN_4135c0, ())
