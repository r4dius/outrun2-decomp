// Game functions of the m3 share (hundred-and-fifth batch).
#include "matching.h"

struct Node_m3da
{
    struct
    {
        int id;
        int s;
    } e[10];
};

extern int g_84ce7c[];
extern int g_84ce88[];
extern int g_84ce94[];
extern int g_84d6c0[];
int FUN_44f880(int);
void FUN_44fc60(int, int *, int *, int *);
int FUN_44fd80(int, int);

#define TABLE_M3DA(s) ((int *)g_84d6c0[s])

int FUN_4f0430(int file, int slot)
{
    int size;
    int ret = 1;
    switch (g_84ce7c[slot])
    {
    case 1:
        if (FUN_44f880(g_84ce88[slot]))
        {
            FUN_44fc60(g_84ce88[slot], &g_84d6c0[slot], &size, &g_84ce94[slot]);
            if (TABLE_M3DA(slot)[0])
            {
                int i = 0;
                do
                {
                    TABLE_M3DA(slot)[i] += g_84d6c0[slot];
                    for (int k = 0; k < 10; k++)
                    {
                        if (((Node_m3da *)TABLE_M3DA(slot)[i])->e[k].s)
                            ((Node_m3da *)TABLE_M3DA(slot)[i])->e[k].s += g_84d6c0[slot];
                    }
                    i += 2;
                } while (TABLE_M3DA(slot)[i]);
            }
            g_84ce88[slot] = 0;
            g_84ce7c[slot] = 2;
            ret = 0;
        }
        break;
    case 0:
        if (!file)
        {
            g_84ce7c[slot] = 2;
            ret = 0;
        }
        else
        {
            if (slot == 0)
                g_84ce88[0] = FUN_44fd80(file, 7);
            else
                g_84ce88[slot] = FUN_44fd80(file, 2);
            g_84ce7c[slot] = 1;
        }
        break;
    default:
        ret = 0;
    }
    return ret;
}
KEEP_FUNCTION(FUN_4f0430)
