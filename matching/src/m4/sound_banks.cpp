// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// Sound bank slots: loading and releasing banks by code.
#include "matching.h"
#include <stdio.h>
#include <stdlib.h>

struct Voice_4278d0
{
    short a;
    unsigned short id;
    char pad4[0x10];
};
extern Voice_4278d0 g_7763e0_v[577];

struct BankDef_427700
{
    const char *name;
    short *voices;
    int pad8;
};
extern BankDef_427700 g_6242e8[];
extern const char *g_754a88[];
extern int g_754b0c;
extern int g_95b210;
extern char g_95b248;
extern unsigned short g_956128[];
extern int g_956144;
extern int g_956110;
extern int g_9560ec;
extern const char g_625e50[];
extern const char g_625e64[];

void FUN_42f160(unsigned int id);
int FUN_42f290(int id);
void FUN_4021b0(const char *format, ...);
int FUN_42f620(int slot, const char *name);

struct Guid_42f4c0
{
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};

struct WaveFormat_42f4c0
{
    unsigned short wFormatTag;
    unsigned short nChannels;
    unsigned int nSamplesPerSec;
    unsigned int nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
};

struct SampleRec_42f4c0
{
    int id;
    int size;
    char data[1];
};

struct VoiceInfo_42f4c0
{
    short a;
    unsigned short id;
    char pad4[4];
    unsigned short rate;
    char pada[6];
    void *buffer;
};
extern VoiceInfo_42f4c0 g_7763e0_i[577];

struct MusicBuf_42f4c0
{
    void *buffer;
    int pad;
};
extern MusicBuf_42f4c0 g_7790f8[];
extern unsigned int g_771be8[];
extern int g_774170[];
extern int g_773868[];
extern Guid_42f4c0 g_607968_g[1];
extern void *g_74358c;
struct Manager_411f60;
struct C_625d40;
long __stdcall FUN_411cd0(int type, Manager_411f60 *mgr, C_625d40 **out, unsigned char *data, unsigned long size,
                          WaveFormat_42f4c0 *wfx, unsigned long flags, Guid_42f4c0 guid, unsigned long count);

// NONMATCHING: EXE picks the music flags with a branch and loads the counts after the flags
void FUN_42f4c0(SampleRec_42f4c0 *r, int slot)
{
    WaveFormat_42f4c0 fmt;
    fmt.wFormatTag = 1;
    fmt.nChannels = 1;
    fmt.nBlockAlign = 2;
    fmt.wBitsPerSample = 0x10;
    fmt.cbSize = 0;
    bool music = slot == 5;
    while (r->id != -1)
    {
        fmt.nSamplesPerSec = g_7763e0_i[r->id].rate;
        fmt.nAvgBytesPerSec = fmt.nBlockAlign * fmt.nSamplesPerSec;
        if (music)
        {
            int flags = g_771be8[r->id] < 100 ? 0xe8 : 0xe0;
            int n = g_774170[r->id];
            if (!n)
                n = 1;
            FUN_411cd0(1, (Manager_411f60 *)g_74358c, (C_625d40 **)&g_7790f8[r->id].buffer, (unsigned char *)r->data, r->size, &fmt, flags,
                       g_607968_g[0], n);
        }
        else if (r->id != 0x240)
        {
            int n = g_773868[r->id];
            if (!n)
                n = 1;
            FUN_411cd0(1, (Manager_411f60 *)g_74358c, (C_625d40 **)&g_7763e0_i[r->id].buffer, (unsigned char *)r->data, r->size, &fmt,
                       0xe0, g_607968_g[0], n);
        }
        r = (SampleRec_42f4c0 *)(r->data + r->size);
    }
}

struct File_42f620
{
    struct Info
    {
        char pad[0x10];
        int size;
    } *info;
};

static inline int FileSize_42f620(File_42f620 *f)
{
    return f ? f->info->size : 0;
}

struct Bank_42f620
{
    void *data;
    int pad4;
    int state;
    File_42f620 *file;
    int stream;
};
extern Bank_42f620 g_95a450_b[];
extern "C" __declspec(dllimport) unsigned long __stdcall ResumeThread(void *thread);
extern void *g_955a5c;
extern const char g_626918[];
extern const char g_626914[];
extern const char g_6268f8[];
File_42f620 *FUN_4239c0_f(const char *, const char *);
int FUN_423cf0_f(void *, int, int, File_42f620 *, int);
int FUN_423e30_f(File_42f620 *, int);
void FUN_423bd0_f(File_42f620 *);

// NONMATCHING: EXE loads the size chain into eax (3052 picks ecx for the first load)
int FUN_42f620(int slot, const char *name)
{
    char path[512];
    int ret;
    if (!g_95b248)
        return 1;
    ret = 0;
    Bank_42f620 *b = &g_95a450_b[slot];
    ResumeThread(g_955a5c);
    switch (b->state)
    {
    case 0:
        sprintf(path, g_626918, name);
        b->file = FUN_4239c0_f(path, g_626914);
        if (b->file)
        {
            b->state = 1;
            FUN_4021b0(g_6268f8, slot, path);
        }
        break;
    case 1:
        b->data = malloc(FileSize_42f620(b->file));
        b->stream = FUN_423cf0_f(b->data, FileSize_42f620(b->file), 0, b->file, 0);
        b->state = 2;
    case 2:
        if (FUN_423e30_f(b->file, b->stream))
        {
            FUN_42f4c0((SampleRec_42f4c0 *)b->data, slot);
            FUN_423bd0_f(b->file);
            b->state = 6;
        }
        break;
    default:
        ret = 1;
        break;
    }
    return ret;
}

int FUN_4278d0(int id)
{
    if (g_95b248)
    {
        id &= 0x7f;
        FUN_42f160(id);
        FUN_4021b0(g_625e50, id);
        FUN_42f290(id);
        g_956128[id] = 0xff;
        g_956144 = -1;
        for (int i = 0; i < 12; i++)
        {
            if (g_956128[i] != 0xff)
                g_956144 = i;
        }
        for (int j = 0; j < 577; j++)
        {
            if (g_7763e0_v[j].id == id)
            {
                g_7763e0_v[j].id = 0xff;
                g_7763e0_v[j].a = 0;
            }
        }
    }
    return 1;
}

int FUN_4278c0(unsigned short code)
{
    return FUN_4278d0(code >> 8);
}
KEEP_FUNCTION(FUN_4278c0)

void FUN_4276b0()
{
    for (int i = 0; i < 12; i++)
    {
        if (i != 5 && i != 10 && i != 11 && g_956128[i] != 0xff)
            FUN_4278d0(i & 0xff);
    }
    g_9560ec = 0;
    g_956110 = 0;
}
KEEP_FUNCTION(FUN_4276b0)

int FUN_427700(unsigned short code)
{
    char path[256];
    int ret;
    const char *name;
    if (!g_95b248)
        return 0;
    int slot;
    int bank = code;
    slot = (code >> 8) & 0x3f;
    bank &= 0xff;
    if (g_956128[slot] == bank)
        return 0;
    ret = 1;
    switch (g_956110)
    {
    case 0:
        if (code & 0x8000)
            sprintf(path, g_625e64, g_754a88[g_95b210 + g_754b0c * 6], g_6242e8[bank].name);
        if (g_956128[slot] != 0xff)
            FUN_4278d0(slot);
        g_956110 = ret;
        break;
    case 1:
        if ((code & 0x8000) && !(code & 0x4000))
        {
            sprintf(path, g_625e64, g_754a88[g_95b210 + g_754b0c * 6], g_6242e8[bank].name);
            name = path;
        }
        else
            name = g_6242e8[bank].name;
        if (!FUN_42f620(slot, name))
            break;
        g_956128[slot] = bank;
        if (slot > g_956144)
            g_956144 = slot;
        {
            short *v = g_6242e8[bank].voices;
            short n = *v++;
            ret = 0;
            for (int i = 0; i < n; i++)
            {
                g_7763e0_v[v[i]].id = slot;
                g_7763e0_v[v[i]].a = i;
            }
        }
        g_9560ec = ret;
        g_956110 = ret;
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}
KEEP_FUNCTION(FUN_427700)
