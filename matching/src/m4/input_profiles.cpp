// Applies saved controller profiles to the matching input devices.
#include "matching.h"
#include <string.h>

struct Guid_4040f0
{
    unsigned char bytes[16];
};

struct Pair_4040f0
{
    int a;
    int b;
};

struct Profile_4040f0
{
    char enabled;
    char pad1[3];
    Guid_4040f0 guid;
    char pad14[0x1c];
    char name[0x40];
    Pair_4040f0 pairs[8];
};
extern Profile_4040f0 g_7c211c[4];

struct Device_4040f0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void SetNames(char *name, char *label);
    virtual void SetPair(int index, int a, int b);

    char pad4[0x38];
    Guid_4040f0 guid;
};

extern Device_4040f0 *g_8606d4_d[];
extern int g_95aec4;

void FUN_4040f0()
{
    for (int d = 0; d < g_95aec4; d++)
    {
        int match = -1;
        for (int i = 0; i < 4; i++)
        {
            if (g_7c211c[i].enabled)
            {
                Guid_4040f0 guid = g_8606d4_d[d]->guid;
                int diff = memcmp(&guid, &g_7c211c[i].guid, sizeof(guid));
                if (diff == 0)
                    match = i;
            }
        }
        if (match != -1)
        {
            g_8606d4_d[d]->SetNames(g_7c211c[match].name, g_7c211c[match].pad14);
            for (int k = 0; k < 8; k++)
                g_8606d4_d[d]->SetPair(k, g_7c211c[match].pairs[k].a, g_7c211c[match].pairs[k].b);
        }
    }
}
