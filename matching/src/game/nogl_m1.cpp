// flags: /O2 /Ob1 /Gy /arch:SSE
// Functions that the EXE calls as opaque (not link-time code generated).
#include "matching.h"
#include <string.h>

struct Course_4e1a70
{
    int a;
    int b;
    int c;
};
struct Record_7b17f0
{
    int words[0x103];
};
extern Record_7b17f0 *g_7b17f0;
extern Record_7b17f0 g_7c23e0_rec;
extern int g_7b17f8;

struct Obj_4e1bb0
{
    char pad0[0x9c94];
    Course_4e1a70 courses[1];

    Record_7b17f0 *FUN_4e1bb0(int i);
};

Record_7b17f0 *Obj_4e1bb0::FUN_4e1bb0(int i)
{
    int id = courses[i].a;
    if (id == g_7b17f8)
        memcpy(&g_7b17f0[id], &g_7c23e0_rec, sizeof(Record_7b17f0));
    return &g_7b17f0[id];
}
KEEP_METHOD(Record_7b17f0 *, Obj_4e1bb0, FUN_4e1bb0, (int))

extern int g_8367ec;
extern char g_8369a8;
extern char g_836918;
void FUN_43f900(int);
void FUN_424940(int);

void FUN_499e80()
{
    g_8367ec = 0;
    g_8369a8 = 0;
    g_836918 = 0;
    FUN_43f900(0x1e0);
    FUN_424940(0);
}
KEEP_FUNCTION(FUN_499e80)

struct Node_44d720;
int FUN_44d720(const char *name, void *a2, int *a3, int id, int single, int a6, int shuffle, Node_44d720 *preset, int count, int a10);
char FUN_43f860();
extern char g_830394_c;
extern int g_635f34;
extern int g_635f38;
extern int g_7d33b0;
int FUN_43d950(int v, char b0, char b1);
extern const char g_5c1670[];
extern const char g_5c179c[];
extern const char g_5c1790[];
extern const char g_5c177c[];
extern const char g_5c1768[];
extern const char g_5c174c[];
extern const char g_5c1734[];
extern const char g_5c1710[];
extern const char g_5c16f0[];
extern const char g_5c16d4[];
extern const char g_5c16bc[];
extern const char g_5c1698[];
extern const char g_5c1678[];
extern const char g_5a4360[];
extern const char g_5a434c[];
extern const char *g_656224[];
extern const char *g_656210[];
extern const char *g_6561fc[];
extern const char *g_6561e8[];
extern const char *g_6561d4[];

char FUN_48b550(int *a1, int idx, char flag)
{
    if (idx < 60)
    {
        char b1 = 0;
        char b0 = 0;
        int v = idx;
        if (idx >= 30)
        {
            b1 = 1;
            v = idx - 30;
        }
        if (v >= 15)
        {
            b0 = 1;
            v -= 15;
        }
        g_635f38 = 0;
        g_7d33b0 = 0;
        int r = FUN_43d950(v, b0, b1);
        g_635f34 = r;
        if (r == 0)
            g_635f34 = 60;
        else if (r == 15)
            g_635f34 = 61;
        if (flag)
        {
            switch (g_635f34)
            {
            case 0:
            case 60:
                g_635f34 = 0x3e;
                break;
            case 30:
                g_635f34 = 0x40;
                break;
            case 15:
            case 61:
                g_635f34 = 0x3f;
                break;
            case 45:
                g_635f34 = 0x41;
                break;
            }
        }
        return FUN_44d720(g_5c179c, (void *)g_5c1670, a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    }
    if (idx <= 64)
        return FUN_44d720(g_5c179c, (void *)(FUN_43f860() && g_830394_c ? g_656224[idx] : g_656210[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx <= 69)
        return FUN_44d720(g_5c1790, (void *)(FUN_43f860() && g_830394_c ? g_656210[idx] : g_6561fc[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx <= 74)
        return FUN_44d720(g_5c177c, (void *)(FUN_43f860() && g_830394_c ? g_6561fc[idx] : g_6561e8[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx <= 79)
        return FUN_44d720(g_5c1768, (void *)(FUN_43f860() && g_830394_c ? g_6561e8[idx] : g_6561d4[idx]), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 80)
        return FUN_44d720(g_5a4360, (void *)(FUN_43f860() && g_830394_c ? g_5c174c : g_5c1734), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 81)
        return FUN_44d720(g_5a4360, (void *)(FUN_43f860() && g_830394_c ? g_5c1710 : g_5c16f0), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 82)
        return FUN_44d720(g_5a434c, (void *)(FUN_43f860() && g_830394_c ? g_5c16d4 : g_5c16bc), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    if (idx == 83)
        return FUN_44d720(g_5a434c, (void *)(FUN_43f860() && g_830394_c ? g_5c1698 : g_5c1678), a1, 0, 0, 1, 0, 0, 0, 0) ? 1 : 0;
    return 0;
}
KEEP_FUNCTION(FUN_48b550)


extern char g_7de784;

int FUN_456d50()
{
    return g_7de784 != 0;
}

struct Obj_4474e0
{
    char pad[0x28];
    unsigned char bits[16];

    bool FUN_4474e0(int bit);
};

bool Obj_4474e0::FUN_4474e0(int bit)
{
    if (bits[bit / 8] & (unsigned char)(1 << bit % 8))
        return true;
    return false;
}
