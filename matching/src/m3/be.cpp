// Game functions from 0x4b99e0 upwards (fifty-seventh batch).
#include "matching.h"

struct Car_m3be
{
    unsigned short id;

    void FUN_4f4740(int);
};

struct Net_m3be
{
    char pad0[0x14];
    int count;
    Car_m3be *cars[10];
    unsigned short ids[10];
    int idCount;
    Car_m3be *self;
    Car_m3be *host;
    char pad60[0x86 - 0x60];
    unsigned short pending[4];

    void FUN_454bb0(Car_m3be *);
};
extern Net_m3be *g_7d68ac;
Net_m3be **g_7d68ac_addr_be = &g_7d68ac;

struct Reader_m3be
{
    char pad0[4];
    int size;
    char pad8[4];
    int pos;

    void FUN_491860(void *, int);
};

// NONMATCHING: EXE reloads g_7d68ac after each store into the network object
bool FUN_515440(Reader_m3be *r)
{
    int i = 0;
    bool ok;
    unsigned char flag;
    unsigned short id;
    g_7d68ac->idCount = 0;
    ok = true;
    while (r->pos < r->size)
    {
        r->FUN_491860(&id, 2);
        r->FUN_491860(&flag, 1);
        unsigned short cur = id;
        unsigned char f = flag;
        g_7d68ac->ids[g_7d68ac->idCount] = cur;
        g_7d68ac->idCount++;
        while (i < g_7d68ac->count && cur > g_7d68ac->cars[i]->id)
        {
            Car_m3be *c = g_7d68ac->cars[i];
            if (c != g_7d68ac->self && c != g_7d68ac->host)
                g_7d68ac->FUN_454bb0(c);
            else
                i++;
        }
        if (i < g_7d68ac->count && g_7d68ac->cars[i]->id == cur)
        {
            if (g_7d68ac->cars[i] != g_7d68ac->self)
                g_7d68ac->cars[i]->FUN_4f4740(f);
            i++;
        }
        else if (cur != g_7d68ac->self->id && cur != g_7d68ac->host->id)
        {
            for (int k = 0; k < 4; k++)
            {
                if (g_7d68ac->pending[k] == 0)
                {
                    g_7d68ac->pending[k] = cur;
                    break;
                }
            }
            ok = false;
        }
    }
    while (i < g_7d68ac->count)
    {
        Car_m3be *c = g_7d68ac->cars[i];
        if (c != g_7d68ac->self && c != g_7d68ac->host)
            g_7d68ac->FUN_454bb0(c);
        else
            i++;
    }
    return ok;
}
KEEP_FUNCTION(FUN_515440)
