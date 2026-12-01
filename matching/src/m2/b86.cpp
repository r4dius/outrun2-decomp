#include "matching.h"

struct Slot_81373c
{
    char pad0[0x14];
    int vals[4];
    char pad24[0xfd4 - 0x24];
};

struct Obj_480df0
{
    char pad0[0xc];
    char *data;
    char pad10[0x26 - 0x10];
    short w26;
    char pad28[0x32 - 0x28];
    char b32;
};

extern Slot_81373c *g_81373c;
extern char g_810447;
extern char g_810446;
extern char g_810444;
extern char g_80fb45;
extern char g_810450;
extern char g_813738;
extern char g_80fb44;
extern char g_813730;
extern int g_813734;
extern char g_627110[];
extern char g_6255d5[];
extern char g_5b44e8[];
extern char g_5b44e4[];
extern char g_5b44d8[];
extern char g_5b44ac[];
extern int g_64e888[];
extern int g_64e87c[];
int FUN_450780();
int FUN_450610(int a, int b);
int FUN_451180(int);
short FUN_449a80(Obj_480df0 *o, char *name);
int FUN_43f960();
int FUN_5802dd(char *, const char *, ...);
void FUN_4169d0(Obj_480df0 *o, char *name, int one, int a, int b, int c, int extra, int flag, int course);

// NONMATCHING: the EXE reloads g_81373c around FUN_450610 and orders the sprintf arguments differently (0.71)
int FUN_480df0(Obj_480df0 *o, int course, int extra)
{
    char buf[0x100];
    if (o->b32)
    {
        int idx = FUN_450780();
        for (int i = 0; i < 4; i++)
            g_81373c[idx].vals[i] = FUN_450610(idx, i);
        g_81373c[idx].vals[2] = FUN_451180(0);
    }
    char *name = o->data + 0x40;
    char c47 = g_810447;
    char c46 = g_810446;
    o->w26 = -1;
    o->w26 = FUN_449a80(o, name);
    int k = c46;
    int flag = 0;
    if (FUN_43f960() && course >= 10 && course <= 14)
        flag = 1;
    int z = 0;
    if (g_810444 == 0 || g_810444 == 2)
        z = 1;
    g_80fb45 = c46;
    g_810450 = (char)course;
    g_813738 = c47;
    g_80fb44 = (char)extra;
    g_813730 = (char)z;
    g_813734 = flag;
    FUN_5802dd(buf, g_5b44ac, g_5b44d8, z ? g_5b44e8 : g_5b44e4, g_64e87c[k], g_64e888[c47], course,
               (char)extra, flag ? g_627110 : g_6255d5);
    FUN_4169d0(o, name, 1, g_813730, (unsigned char)g_80fb45, (unsigned char)g_813738, extra, g_813734, course);
    return 0;
}

struct Car_4506b0;
extern Car_4506b0 *g_799d18_c4506b0;
extern int g_7d3948;
extern int g_7d3738;
extern int g_7d3698;
bool FUN_48b350();
float FUN_4506b0(Car_4506b0 *car);
void FUN_449b30(unsigned short *h, unsigned short *m, unsigned short *s, unsigned short *ms, unsigned int frames, float frac);
int FUN_449c10(unsigned short h, unsigned short m, unsigned short s, unsigned short ms);

// NONMATCHING: our build reuses the argument slot for a time field and selects the fallback with cmove (0.67)
int FUN_451180(int mode)
{
    if (mode && FUN_48b350())
    {
        Car_4506b0 *car = g_799d18_c4506b0;
        unsigned int frames = g_7d3948;
        float frac = FUN_4506b0(car);
        int ms;
        int s;
        int m;
        int h;
        FUN_449b30((unsigned short *)&h, (unsigned short *)&m, (unsigned short *)&s, (unsigned short *)&ms, frames, frac);
        int r = FUN_449c10(h, m, s, ms);
        return r == -1 ? 0 : r;
    }
    int r = FUN_43f960() ? g_7d3738 : g_7d3698;
    return r == -1 ? 0 : r;
}

KEEP_FUNCTION(FUN_451180)

#include "d3d9_min.h"

struct Group_4521c0
{
    int ids[3];
    char padc[0x30 - 0xc];
    float values[2];
    int flags[2];
    char pad40[0x50 - 0x40];
    float mat[16];
};

struct Pads_4521c0
{
    Group_4521c0 groups[2];
};

extern IDirect3DDevice9 *g_89bd60_device;
void *FUN_411220();
void FUN_409f90(void *);
void FUN_40a190(float *);
void FUN_40a010();
void FUN_452080(int id, float v);
extern float g_62813c;

// NONMATCHING: the threshold compare operand order and the cached pad value register differ (0.63)
void FUN_4521c0(Pads_4521c0 *pads)
{
    FUN_409f90(FUN_411220());
    g_89bd60_device->SetRenderState(7, 0);
    for (int i = 0; i < 2; i++)
    {
        Group_4521c0 *g = &pads->groups[i];
        FUN_40a190(g->mat);
        int j = i;
        do
        {
            if (pads->groups[i].flags[j])
            {
                float v = pads->groups[i].values[j];
                if (!(g_62813c >= v))
                {
                    switch (j)
                    {
                    case 0:
                        if (g->ids[0] != -1)
                            FUN_452080(g->ids[0], v);
                        if (g->ids[1] != -1)
                            FUN_452080(g->ids[1], v);
                        break;
                    case 1:
                        if (g->ids[2] != -1)
                            FUN_452080(g->ids[2], v);
                        break;
                    }
                }
            }
            if (i)
                j--;
            else
                j++;
        } while (i ? j >= 0 : j < 2);
    }
    g_89bd60_device->SetRenderState(7, 1);
    FUN_40a010();
}

KEEP_FUNCTION(FUN_4521c0)
