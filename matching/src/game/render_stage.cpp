// Texture-stage combiner setup.
#include "matching.h"
#include "d3d9_min.h"

struct StageOp_40b800
{
    int color;
    int alpha;
    int color2;
    int alpha2;
    char pad10[0x10];
};

struct Stage_40b800
{
    int count;
    int count2;
    StageOp_40b800 ops[9];
};
extern Stage_40b800 g_89b638_s[];
extern int g_89b5e4[];
extern int g_89bc00;
extern int g_89edc8[3];
extern int g_89edd0;

// NONMATCHING: the EXE hoists s * 0x128 into ecx once and takes mode in edx; we recompute the index per case
void FUN_40b800(int mode, int s)
{
    if (g_89b5e4[s] == mode)
        return;
    g_89b5e4[s] = mode;
    g_89bc00 = 1;
    if (s == 0)
    {
        g_89edc8[0] = 0;
        if (mode == 4 && g_89edd0 == 1)
        {
            mode = 5;
            g_89edc8[0] = 1;
        }
    }
    switch (mode)
    {
    case 1:
        g_89b638_s[s].ops[0].color = 0;
        g_89b638_s[s].ops[0].alpha = 0xc0;
        break;
    case 2:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | 0x200000;
        g_89b638_s[s].ops[0].alpha = 0xc0;
        break;
    case 4:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16);
        g_89b638_s[s].ops[0].alpha = 0xc0;
        break;
    case 5:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16);
        g_89b638_s[s].ops[0].alpha = 0x100c0;
        break;
    case 6:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16);
        g_89b638_s[s].ops[0].alpha = 0x200c0;
        break;
    case 7:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | 0x200020;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 8:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | 0x200020;
        g_89b638_s[s].ops[0].alpha = 0x8c00;
        break;
    case 9:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | 0x200020;
        g_89b638_s[s].ops[0].alpha = 0x18c00;
        break;
    case 10:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | 0x20e020;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 11:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | (s + 8) | 0x200020;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 12:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | 0x140034;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 13:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | ((s + 8) << 16) | (s + 8) | 0x100030;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 14:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | 0x110031;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 15:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | (s + 8) | 0x300030;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 16:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16) | (((s != 0) * 8 + 4) << 8) | ((s != 0) * 8 + 4) | 0x100030;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 17:
        g_89b638_s[s].ops[0].alpha = 0xc0;
        if (!(s < 3))
            g_89b638_s[s].ops[0].color = ((s + 8) << 24) | ((s + 8) << 16);
        else
            g_89b638_s[s].ops[0].color = ((s + 8) << 24) | ((s + 9) << 16);
        break;
    case 18:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 8) | (s + 8) | 0x200010;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 19:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16) | (s + 8) | 0x2010;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 20:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16) | ((s + 8) << 8) | 0x30000020;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 21:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16) | ((s + 8) << 8) | 0x20001020;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 24:
        g_89b638_s[s].ops[0].color = ((s + 8) << 24) | (((s != 0) * 8 + 4) << 16);
        g_89b638_s[s].ops[0].alpha = 0x20c0;
        break;
    case 25:
        g_89b638_s[s].ops[0].color = ((s + 8) << 8) | ((s != 0) * 8 + 4) | 0x1200000;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    case 26:
        g_89b638_s[s].ops[0].color = ((s + 8) << 16) | ((s != 0) * 8 + 4) | 0x1002100;
        g_89b638_s[s].ops[0].alpha = 0xc00;
        break;
    default:
        if (s > 0)
        {
            g_89b638_s[s].count = 0;
            return;
        }
        g_89b638_s[s].ops[0].color = (((s != 0) * 8 + 4) << 24) | 0x200000;
        g_89b638_s[s].ops[0].alpha = 0xc0;
        break;
    }
    g_89b638_s[s].count = 1;
}

struct Slot_89b5fc
{
    int used;
    char pad4[0xc];
};
extern Slot_89b5fc g_89b5fc[];
extern IDirect3DDevice9 *g_89bd60_device;
extern int g_95ded4[4];
extern int g_73e2a4;
void FUN_411230(int mode, int i);

// NONMATCHING: 40b800 convention (the EXE passes s in eax, mode in edx)
void FUN_40c150(int s)
{
    Slot_89b5fc *slot = &g_89b5fc[s];
    if (slot->used)
    {
        slot->used = 0;
        g_89bc00 = 1;
    }
    FUN_40b800(3, s);
    g_89bd60_device->SetTexture(s, 0);
    g_95ded4[s] = 0;
    FUN_411230(0, s);
    g_73e2a4 = -1;
}

extern int g_89bd30[];
extern int g_73e2a8;

// NONMATCHING: 40b800 convention (the EXE passes s in eax, mode in edx)
void FUN_40c4a0(int s)
{
    FUN_40b800(3, s);
    if (g_89bd30[s] != 3)
    {
        g_89b638_s[s].ops[0].alpha2 = 0xc0;
        g_89bd30[s] = 3;
        g_89bc00 = 1;
        g_89b638_s[s].ops[0].color2 = (((s != 0) * 8 + 4) << 24) | 0x10301010;
        g_89b638_s[s].count2 = 1;
    }
    Slot_89b5fc *slot = &g_89b5fc[s];
    if (slot->used)
    {
        slot->used = 0;
        g_89bc00 = 1;
    }
    g_89bd60_device->SetTexture(s, 0);
    g_95ded4[s] = 0;
    FUN_411230(0, s);
    g_73e2a8 = -1;
}

// NONMATCHING: 40b800 convention (the EXE passes s in eax, mode in edx)
void FUN_40c8d0(int s)
{
    FUN_40b800(3, s);
    if (g_89bd30[s] != 3)
    {
        g_89b638_s[s].ops[0].alpha2 = 0xc0;
        g_89bd30[s] = 3;
        g_89bc00 = 1;
        g_89b638_s[s].ops[0].color2 = (((s != 0) * 8 + 4) << 24) | 0x10301010;
        g_89b638_s[s].count2 = 1;
    }
    Slot_89b5fc *slot = &g_89b5fc[s];
    if (slot->used)
    {
        slot->used = 0;
        g_89bc00 = 1;
    }
    g_89bd60_device->SetTexture(s, 0);
    g_95ded4[s] = 0;
    FUN_411230(0, s);
}

extern unsigned char g_79fccb;
extern unsigned char *g_79f5ec;
extern int g_89edd4;
extern int g_89edd8;
extern int g_89eddc;
void FUN_40cbc0(void *p);
void FUN_422f20();

// NONMATCHING: callees 40c8d0/40c4a0 take s in esi and 40cbc0 its pointer in eax in the EXE
void FUN_40be70(int mode)
{
    if (!(g_79fccb & 3))
        return;
    unsigned char *f = g_79f5ec;
    if (mode != 2)
    {
        if (mode > 4 && mode <= 8)
        {
            if (*f & 1)
                FUN_40c150(2);
            if ((*f & 8) && mode != 8)
                FUN_40c8d0(3);
            if (*f & 4)
                FUN_40c4a0(3);
            g_89eddc = g_89edd8 = g_89edd4 = 0;
        }
        if (mode == 8 && (*f & 2))
            FUN_40cbc0(f + 0x90);
    }
    else if (*f & 4)
        FUN_422f20();
}
KEEP_FUNCTION(FUN_40be70)

void FUN_404540();
int FUN_404600(int idx);
void FUN_408f90(int a, int b, int c, int d, int e);
void FUN_409430(int a, int i, int v, int w);
extern DWORD g_89a54c;
extern int g_89a530;
extern int g_89a538[3];

// Disabled: as a second caller of 404600 it makes LTCG drop the ecx argument of 40ae80
// (404600 and 40ae80 stop matching). Revisit once 408f90 and 409430 are written.
#if 0
void FUN_408880()
{
    FUN_404540();
    FUN_404600(0);
    g_89bd60_device->GetRenderState(0x1c, &g_89a54c);
    g_89a530 = 0;
    FUN_408f90(-1, 0, 0, 0, 0);
    for (int i = 0; i < 3; i++)
    {
        g_89a538[i] = 0x22400;
        FUN_409430(-1, i, 0x22400, 0);
    }
}
KEEP_FUNCTION(FUN_408880)
#endif
