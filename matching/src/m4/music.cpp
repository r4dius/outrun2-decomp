// flags: /O2 /Ob1 /GL /Gy /GS
// Streamed music track start and volume.
#include "matching.h"
#include "win32_min.h"
#include <math.h>
#include <stdio.h>

struct Guid_42f4c0
{
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};

struct Manager_411f60;
struct C_625d3c;
struct Sound_412ad0
{
    long FUN_412b60(int index, long volume);
};

struct Voice_42fc90
{
    IDirectSoundBuffer *buffer;
    char pad4[0x44];
};

struct Sound_4124e0
{
    int vptr;
    Voice_42fc90 *voices;
    DWORD bufferSize;
    void *waveFile;
    DWORD count;
    DWORD flags;

    HRESULT FUN_412770(DWORD playFlags, LONG volume, LONG frequency, LONG pan, float x, float y);
    HRESULT FUN_4129c0(int index);
    void SetVolume(LONG volume)
    {
        if (flags & 0x80)
            voices[0].buffer->SetVolume(volume);
    }
};

struct Deletable_42fba0
{
    virtual ~Deletable_42fba0();
};

HRESULT __fastcall FUN_411f60(Manager_411f60 *mgr, DWORD notifyCount, C_625d3c **out, char *name, int type, DWORD flags,
                              Guid_42f4c0 guid, DWORD notifySize);
long FUN_412930(Sound_412ad0 *s, int index);

extern char g_95b248;
extern C_625d3c *g_95b24c;
extern LONG g_95b240;
extern const char *g_771ad8[];
extern const char g_6268ec[];
extern Guid_42f4c0 g_607968_g[1];
extern Manager_411f60 *g_74358c_m;

void FUN_42fba0(int track)
{
    char path[256];
    if (!g_95b248)
        return;
    if (g_95b24c)
        delete (Deletable_42fba0 *)g_95b24c;
    g_95b24c = 0;
    if (track == -1)
        return;
    sprintf(path, g_6268ec, g_771ad8[track]);
    FUN_411f60(g_74358c_m, 3, &g_95b24c, path, 3, 0x80, g_607968_g[0], 0x40000);
    Sound_4124e0 *music = (Sound_4124e0 *)g_95b24c;
    if (music && g_95b240 > -10000)
        music->FUN_412770(1, g_95b240, -1, 0, 0.0f, 0.0f);
}

// NONMATCHING: 0.974: the EXE loads -10000 before the volume for the equality test
void FUN_42fc90(float level)
{
    if (!g_95b248)
        return;
    volatile float volume;
    if (level > 0.0f)
        volume = (float)log10(level) * 3000.0f - 600.0f;
    else
        volume = -10000.0f;
    Sound_4124e0 *music = (Sound_4124e0 *)g_95b24c;
    if (music)
    {
        if (g_95b240 == -10000 && volume > -10000.0f)
        {
            music->FUN_412770(1, (LONG)volume, -1, 0, 0.0f, 0.0f);
            g_95b240 = (LONG)volume;
            return;
        }
        if (-10000.0f == volume)
        {
            FUN_412930((Sound_412ad0 *)music, 0);
            g_95b240 = (LONG)volume;
            return;
        }
        music->SetVolume((LONG)volume);
    }
    g_95b240 = (LONG)volume;
}

struct Effect_42f1a0
{
    short a;
    unsigned short id;
    char pad4[8];
    unsigned short level;
    char pade[2];
    Sound_4124e0 *sound;
};
extern Effect_42f1a0 g_7763e0_s[577];
extern int g_957be4;
extern const char g_626924[];
extern const char g_626944[];
extern const char g_626974[];
void FUN_4021b0(const char *format, ...);

void FUN_42f1a0(unsigned int code)
{
    Effect_42f1a0 *e = &g_7763e0_s[code & 0x7ff];
    if (g_957be4 <= 1)
        return;
    if (e)
    {
        if (e->id >= 0xff)
        {
            FUN_4021b0(g_626974, code);
            return;
        }
        Sound_4124e0 *s = e->sound;
        if (!s)
        {
            FUN_4021b0(g_626944, code);
            return;
        }
        LONG volume = (LONG)(log10(g_957be4 * 0.0078125f) * 2000.0f + (e->level - 15) * 300);
        DWORD loop = 0;
        if (code & 0x800)
            loop = 1;
        if (code & 0x1000)
            s->FUN_412770(loop, volume, -1, 1000, 0.0f, 0.0f);
        else if (code & 0x2000)
            s->FUN_412770(loop, volume, -1, -1000, 0.0f, 0.0f);
        else
            s->FUN_412770(loop, volume, -1, 0, 0.0f, 0.0f);
    }
    else
    {
        FUN_4021b0(g_626924, code);
    }
}

extern const char g_626990[];

int FUN_42f0d0(unsigned int code)
{
    if (!g_95b248)
        return 0x80004005;
    unsigned int id = code & 0x7ff;
    if (id == 0x4a9)
    {
        FUN_4021b0(g_626990, code);
        return 0;
    }
    if (code & 0x8000)
    {
        Sound_4124e0 *s = g_7763e0_s[id].sound;
        if (s)
            s->FUN_4129c0(-1);
        return 0;
    }
    if (code & 0x4000)
    {
        FUN_42f1a0((code & 0xfff) | 0x1000);
        FUN_42f1a0(((code + 1) & 0xfff) | 0x2000);
    }
    else
    {
        FUN_42f1a0(code);
    }
    return 0;
}

struct SoundBank;
long FUN_412880(SoundBank *bank, int index);
void FUN_42fa30(int ch);

struct EngineChannel_427630
{
    char pad0[0x14];
    int rpm;
    char pad18[0x248];
};
extern EngineChannel_427630 g_957be8_c[17];

void FUN_427630()
{
    if (!g_95b248)
        return;
    for (int i = 0; i < 577; i++)
    {
        if (g_7763e0_s[i].id < 0xff && i != 64 && g_7763e0_s[i].sound)
            FUN_412880((SoundBank *)g_7763e0_s[i].sound, -1);
    }
    if (g_95b248)
    {
        for (int ch = 0; ch < 17; ch++)
        {
            if (g_957be8_c[ch].rpm)
            {
                g_957be8_c[ch].rpm = 0;
                FUN_42fa30(ch);
            }
        }
    }
}

int FUN_4249f0(unsigned int code)
{
    return FUN_42f0d0(code);
}
KEEP_FUNCTION(FUN_4249f0)

extern int g_9560c0;
extern int g_956124;
extern int g_9563e8[32];

void FUN_4249a0()
{
    int i = g_9560c0;
    for (int k = 0; k < 6; k++)
    {
        i++;
        if (i == 0x20)
            i = 0;
        if (i == g_956124)
            break;
        FUN_42f0d0(g_9563e8[i]);
        g_9563e8[i] = -1;
        g_9560c0 = i;
    }
}

int FUN_412ad0(Sound_412ad0 *s, int index);
extern int g_95b23c;
extern int g_95a448;

// NONMATCHING: EXE passes the value in ecx (LTCG convention)
int FUN_42ee10(unsigned int command, int value)
{
    if (!g_95b248)
        return 0x80004005;
    if (command == 0xa0000400)
    {
        for (int ch = 0; ch < 17; ch++)
        {
            if (g_957be8_c[ch].rpm)
            {
                g_957be8_c[ch].rpm = 0;
                FUN_42fa30(ch);
            }
        }
        return 0;
    }
    if (command == 0xa0000300)
    {
        for (int i = 0; i < 577; i++)
        {
            if (g_7763e0_s[i].id < 0xff && i != 64 && g_7763e0_s[i].sound)
                FUN_412880((SoundBank *)g_7763e0_s[i].sound, -1);
        }
        return 0;
    }
    if (command == 0xa0010000)
    {
        int level = (short)value;
        if (g_95b23c)
        {
            g_95a448 = level;
            level >>= 1;
        }
        else
        {
            level++;
        }
        g_957be4 = level;
        float master = log10(g_957be4 * 0.0078125f) * 4000.0f;
        for (int i = 0; i < 577; i++)
        {
            Sound_4124e0 *s = g_7763e0_s[i].sound;
            if (!s)
                continue;
            LONG volume = (LONG)((g_7763e0_s[i].level - 15) * 300 + master);
            if (!(s->flags & 0x80))
                continue;
            for (DWORD j = 0; j < s->count; j++)
            {
                if (FUN_412ad0((Sound_412ad0 *)s, j))
                    s->voices[j].buffer->SetVolume(volume);
            }
        }
    }
    return 0;
}

// NONMATCHING: FUN_42ee10 takes the value in ecx in the EXE
void FUN_42ef70()
{
    if (!g_95b23c)
    {
        g_95a448 = g_957be4 - 1;
        FUN_42ee10(0xa0010000, g_957be4 >> 1);
        g_95b23c = 1;
    }
}
KEEP_FUNCTION(FUN_42ef70)

// NONMATCHING: FUN_42ee10 takes the value in ecx in the EXE
int FUN_42efa0(short level)
{
    return FUN_42ee10(0xa0010000, (short)(level >> 1));
}
KEEP_FUNCTION(FUN_42efa0)

// NONMATCHING: FUN_42ee10 takes the value in ecx in the EXE
void FUN_42efc0()
{
    if (g_95b23c == 1)
    {
        g_95b23c = 0;
        FUN_42ee10(0xa0010000, g_95a448);
    }
}
KEEP_FUNCTION(FUN_42efc0)

extern int g_956128_d[6];
extern int g_956144;

// NONMATCHING: FUN_42ee10 takes the value in ecx in the EXE
void FUN_424600()
{
    if (!g_95b248)
        return;
    g_956128_d[0] = 0xff00ff;
    g_956128_d[1] = 0xff00ff;
    g_956128_d[2] = 0xff00ff;
    g_956128_d[3] = 0xff00ff;
    g_956128_d[4] = 0xff00ff;
    g_956128_d[5] = 0xff00ff;
    g_956144 = -1;
    FUN_42ee10(0xa0010000, 0x40);
}
KEEP_FUNCTION(FUN_424600)

void FUN_42fd90()
{
    if (!g_95b248)
        return;
    Sound_4124e0 *music = (Sound_4124e0 *)g_95b24c;
    if (music && (music->flags & 0x80))
        music->voices[0].buffer->SetVolume(g_95b240);
    float master = log10(g_957be4 * 0.0078125f) * 4000.0f;
    for (int i = 0; i < 577; i++)
    {
        if (g_7763e0_s[i].sound)
            ((Sound_412ad0 *)g_7763e0_s[i].sound)->FUN_412b60(-1, (LONG)((g_7763e0_s[i].level - 15) * 300 + master));
    }
}
