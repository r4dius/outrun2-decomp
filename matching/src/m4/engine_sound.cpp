// flags: /O2 /Ob1 /GL /Gy
// Engine sound channels: layer volume, pan and pitch updates.
#include "matching.h"
#include "win32_min.h"
#include <math.h>

struct Sound_412ad0
{
    long FUN_412b60(int index, long volume);
    long FUN_412be0(int index, unsigned long frequency);
    long FUN_412c60(int index, long pan);
};

struct Sound_4124e0
{
    HRESULT FUN_412770(DWORD playFlags, LONG volume, LONG frequency, LONG pan, float x, float y);
    HRESULT FUN_4129c0(int index);
};

struct Stream_412d90
{
    HRESULT FUN_412fe0(BOOL looped);
};

struct Fader_4122e0;
void FUN_412120(Fader_4122e0 *f);

struct Sample_42f850
{
    Sound_412ad0 *sound;
    short pad4;
    unsigned short rate;
};
extern Sample_42f850 g_7790f8_e[];

struct Layer_42f850
{
    int sample;
    short x;
    short y;
    short note;
    short level;
    short pitchCurve[8][4];
    short volumeCurve[8][2];
    short panCurve[8][2];
    char pad8c[0x40];
};

struct EngineDef_42f850
{
    int id;
    int pad4;
    int count;
    int padc;
    Layer_42f850 *layers;
};

struct Voice_42f850
{
    int pitch;
    int volume;
    int pan;
    int lastPitch;
    int lastVolume;
    int lastPan;
    int pad18[2];
    int voice;
};

struct Channel_42f850
{
    int volume;
    int pitch;
    int pan;
    int padc[2];
    int rpm;
    int defId;
    EngineDef_42f850 *def;
    Voice_42f850 voices[16];
};
extern Channel_42f850 g_957be8[17];
extern EngineDef_42f850 g_74d2f0[];
extern int g_74d2ec;
extern int g_957be4;
extern char g_95b248;
extern char g_95b250;
extern int g_98abd8;
extern Fader_4122e0 *g_74358c_f;
extern Stream_412d90 *g_95b24c_st;

extern const float g_6281a4;

void FUN_42f850(int ch, int i)
{
    Channel_42f850 *c = &g_957be8[ch];
    Layer_42f850 *d = &c->def->layers[i];
    Voice_42f850 *v = &c->voices[i];
    int voice = v->voice;
    if (voice < 0)
        return;
    int pan = c->pan + v->pan;
    Sound_412ad0 *s = g_7790f8_e[d->sample].sound;
    int level = v->volume;
    float volume = log10(c->volume * (1.0f / 127.0f)) * 2000.0f;
    volume += log10(level * (1.0f / 127.0f)) * 2000.0f;
    volume += log10(g_957be4 * 0.0078125f) * 2000.0f;
    volume += (15 - d->level) * g_6281a4;
    if (volume > 0.0f)
        volume = 0.0f;
    else if (volume < -10000.0f)
        volume = -10000.0f;
    if (level != v->lastVolume)
        s->FUN_412b60(voice, (long)volume);
    if (v->pan != v->lastPan)
        s->FUN_412c60(v->voice, (long)(pan * 0.015625f) * 10000);
}


void FUN_42f980(int ch, int i)
{
    Channel_42f850 *c = &g_957be8[ch];
    Layer_42f850 *d = &c->def->layers[i];
    Voice_42f850 *v = &c->voices[i];
    int voice = v->voice;
    if (voice < 0)
        return;
    int pitch = v->pitch;
    if (pitch == v->lastPitch)
        return;
    unsigned int off = d->sample * sizeof(Sample_42f850);
    float cents = pitch * (1.0f / 3.0f);
    cents += c->pitch * (1.0f / 3.0f);
    float note = (d->note - 60) * (1.0f / 3.0f);
    cents -= note * 341.0f;
    float scale = (float)pow(2.0, (double)(cents * 0.000244140625f));
    ((Sample_42f850 *)((char *)g_7790f8_e + off))->sound->FUN_412be0(voice, (unsigned long)(scale * ((Sample_42f850 *)((char *)g_7790f8_e + off))->rate));
}

void FUN_42f330()
{
    if (!g_95b248)
        return;
    if ((++g_98abd8 & 3) != 0)
        return;
    for (int ch = 0; ch < 17; ch++)
    {
        Channel_42f850 *c = &g_957be8[ch];
        if (!c->def)
            continue;
        Layer_42f850 *d = c->def->layers;
        int count = c->def->count;
        Voice_42f850 *v = c->voices;
        for (int i = 0; i < count; v++, d++, i++)
        {
            int on = v->volume * c->volume;
            if (g_95b250)
                on = 0;
            Sound_412ad0 *s = g_7790f8_e[d->sample].sound;
            if (on && g_957be4 > 1 && v->voice <= -1)
            {
                float x = d->x;
                float y = d->y;
                v->voice = ((Sound_4124e0 *)s)->FUN_412770(1, -10000, -1, 0, x, y);
                v->lastVolume = 0xefffffff;
                v->lastPitch = 0xefffffff;
                v->lastPan = 0xefffffff;
                FUN_42f850(ch, i);
                FUN_42f980(ch, i);
            }
            else if (v->voice >= 0)
            {
                FUN_42f850(ch, i);
                FUN_42f980(ch, i);
                if (!on)
                {
                    ((Sound_4124e0 *)s)->FUN_4129c0(v->voice);
                    v->voice = -1;
                }
            }
        }
    }
    FUN_412120(g_74358c_f);
    if (g_95b24c_st)
        g_95b24c_st->FUN_412fe0(1);
}

void FUN_42f790(int ch, int id);
void FUN_42fa30(int ch);

void FUN_42f790(int ch, int id)
{
    if (g_957be8[ch].defId == id)
        return;
    if (g_957be8[ch].def)
    {
        Layer_42f850 *d = g_957be8[ch].def->layers;
        Voice_42f850 *v = g_957be8[ch].voices;
        for (int k = 16; k; k--)
        {
            if (v->voice >= 0)
            {
                ((Sound_4124e0 *)g_7790f8_e[d->sample].sound)->FUN_4129c0(v->voice);
                v->voice = -1;
            }
            v->volume = 0;
            d++;
            v++;
        }
    }
    int i;
    for (i = 0; i < g_74d2ec; i++)
    {
        if (g_74d2f0[i].id == id)
            break;
    }
    if (i < g_74d2ec)
    {
        g_957be8[ch].def = &g_74d2f0[i];
        g_957be8[ch].defId = id;
    }
}

int FUN_42fb30(int x, short (*curve)[4])
{
    for (int i = 0; i < 7; i++)
    {
        if (x > curve[i][0] && x <= curve[i + 1][0])
        {
            int y0 = ((curve[i][1] << 6) + curve[i][2]) << 4;
            int y1 = ((curve[i + 1][1] << 6) + curve[i + 1][2]) << 4;
            return (y1 - y0) * (x - curve[i][0]) / (curve[i + 1][0] - curve[i][0]) + y0;
        }
    }
    return 0;
}

static inline int Interp_42fa30(short (*curve)[2], int x)
{
    for (int i = 0; i < 7; i++)
    {
        if (x > curve[i][0] && x <= curve[i + 1][0])
            return (curve[i + 1][1] - curve[i][1]) * (x - curve[i][0]) / (curve[i + 1][0] - curve[i][0]) + curve[i][1];
    }
    return 0;
}

void FUN_42fa30(int ch)
{
    Channel_42f850 *c = &g_957be8[ch];
    Layer_42f850 *d = c->def->layers;
    Voice_42f850 *v = c->voices;
    for (int n = c->def->count; n > 0; n--)
    {
        v->lastVolume = v->volume;
        v->lastPitch = v->pitch;
        v->lastPan = v->pan;
        v->volume = Interp_42fa30(d->volumeCurve, c->rpm);
        v->pitch = FUN_42fb30(c->rpm, d->pitchCurve);
        v->pan = Interp_42fa30(d->panCurve, c->rpm);
        d++;
        v++;
    }
}

int FUN_42eff0(int ch, unsigned int command, int value)
{
    if (!g_95b248)
        return 0x80004005;
    switch (command)
    {
    case 0xa5200000:
        g_957be8[ch].pan = value;
        break;
    case 0xa5100000:
        g_957be8[ch].volume = value;
        break;
    case 0xa5000000:
        FUN_42f790(ch, value);
        break;
    case 0xa6000000:
        if (g_957be8[ch].rpm != value)
        {
            g_957be8[ch].rpm = value;
            FUN_42fa30(ch);
        }
        break;
    case 0xa7000000:
        g_957be8[ch].pitch = (g_957be8[ch].pitch & 0x3ff) | (value << 10);
        break;
    case 0xa7100000:
        g_957be8[ch].pitch = (g_957be8[ch].pitch & ~0x3ff) | (value << 4);
        break;
    }
    return 0;
}

struct Command_424820
{
    int ch;
    int command;
    int value;
};
extern Command_424820 g_955ca0[0x58];
extern unsigned int g_623ea4[];
extern int g_956140;
extern int g_955c78;

void FUN_424820()
{
    int i = g_956140;
    for (int k = 0; k < 16; k++)
    {
        i++;
        if (i == 0x58)
            i = 0;
        if (i == g_955c78)
            break;
        FUN_42eff0(g_955ca0[i].ch, g_623ea4[g_955ca0[i].command], g_955ca0[i].value);
        g_956140 = i;
    }
}

struct Mix_424700
{
    int v[7];
};
extern Mix_424700 g_9560f0;
extern Mix_424700 g_9560d0;
extern Mix_424700 g_624238;
extern int g_78026c;
extern int g_955c7c;
char FUN_43f9c0();
void FUN_424b10();
void FUN_425100();
void FUN_427110();
void FUN_424f80();
void FUN_4249a0();

void FUN_424700()
{
    if (!g_95b248)
        return;
    if (g_78026c == 13 || g_78026c == 16)
        g_9560f0 = g_9560d0;
    else
        g_9560f0 = g_624238;
    if (FUN_43f9c0())
    {
        if (g_955c7c)
        {
            FUN_424b10();
            g_955c7c = 0;
        }
    }
    else
    {
        if (g_78026c == 16)
        {
            FUN_425100();
            FUN_427110();
        }
        FUN_424f80();
        g_955c7c = 1;
    }
    FUN_424820();
    FUN_4249a0();
}

extern float g_9560f4;
extern float g_9560f8;
extern float g_9560fc;
extern float g_956100;
extern float g_956104;

int FUN_427a20(int ch, int value)
{
    float scale;
    switch (ch)
    {
    case 0:
    case 1:
        scale = g_9560f4;
        break;
    case 3:
        scale = g_9560f8;
        break;
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        scale = g_9560fc;
        break;
    case 6:
        scale = g_956100;
        break;
    default:
        scale = g_956104;
        break;
    }
    int v = (int)(value * scale);
    if (v < 0)
        return 0;
    if (v > 127)
        return 127;
    return v;
}

extern int g_955ae0[][6];

void FUN_4247b0(int ch, int command, int value)
{
    int tail = g_955c78;
    if (tail == g_956140)
        return;
    if (command == 0)
        value = FUN_427a20(ch, value);
    if (g_955ae0[ch][command] == value)
        return;
    g_955ae0[ch][command] = value;
    g_955ca0[tail].ch = ch;
    g_955ca0[tail].command = command;
    g_955ca0[tail].value = value;
    tail++;
    g_955c78 = tail;
    if (tail == 0x58)
        g_955c78 = 0;
}

static inline void Send_427320(int ch, int command, int value)
{
    int tail = g_955c78;
    if (tail == g_956140)
        return;
    if (command == 0)
        value = FUN_427a20(ch, value);
    if (g_955ae0[ch][command] == value)
        return;
    g_955ca0[tail].ch = ch;
    g_955ca0[tail].command = command;
    g_955ae0[ch][command] = value;
    g_955ca0[tail].value = value;
    tail++;
    g_955c78 = tail;
    if (tail == 0x58)
        g_955c78 = 0;
}

extern int g_623ef8[15];

// NONMATCHING: EXE stores the channel before bumping the queue tail and keeps zero immediates
void FUN_427320()
{
    Send_427320(0, 5, 0x200);
    Send_427320(1, 5, 0x201);
    for (int ch = 2; ch < 0x11; ch++)
        Send_427320(ch, 5, g_623ef8[ch - 2]);
    for (int ch = 0; ch < 0x11; ch++)
    {
        Send_427320(ch, 0, 0);
        Send_427320(ch, 2, 0);
        Send_427320(ch, 1, 0);
        Send_427320(ch, 4, 0);
    }
}
