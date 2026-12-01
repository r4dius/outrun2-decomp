// Game functions of the m3 share (batch ei).
#include "matching.h"

struct Mat_m3ei
{
    float m[16];
};

struct Item_m3ei
{
    void FUN_5222f0(int *);
    void FUN_522360(int *);
    void FUN_522810();
    void FUN_522340(int *);
    void FUN_522620();
    char pad[0x20];
};

struct Slot_m3ei
{
    char pad[0x70];
};

struct Part_m3ei
{
    int key;
    int first;
    int count;
    char padc[0x18];
};

struct Mesh_m3ei
{
    int count;
    int f4;
    Part_m3ei *parts;
    int fc;
    int *indices;
};

struct Model_m3ei
{
    char pad[0x1c];
    Mesh_m3ei *mesh;
};

struct Obj_m3ei
{
    Mat_m3ei *FUN_4f1ec0(int);
};

struct Ev_m3ei
{
    int player;
    int f4;
    int type;
};

extern Model_m3ei *g_82f388[];
extern Item_m3ei g_85a7b8[][16];
extern Slot_m3ei g_857900[];
extern int g_7136d0[];
extern int g_5e6740[];
extern int g_5e6900[];
extern int g_5e6ae0[];
extern int g_7134f0[];
extern int g_713570[];
extern int g_7147a8[];
extern int g_85a730[];
extern int g_85a720;
extern int g_85a714;
extern unsigned int g_85a710;

void FUN_409ef0();
void FUN_40a010();
void FUN_40a170(Mat_m3ei *);
void FUN_514ec0(Obj_m3ei *, int, Slot_m3ei *);

void FUN_515040(Ev_m3ei *e, Obj_m3ei *obj)
{
    Mesh_m3ei *mesh = g_82f388[e->type]->mesh;
    if (!mesh)
        return;
    Part_m3ei *part = mesh->parts;
    int k = 0;
    int *groups = 0;
    int *tex = 0;
    switch (e->type)
    {
    case 5:
    case 6:
    case 7:
    case 8:
        groups = g_5e6740;
        break;
    case 13:
        groups = g_5e6900;
        tex = g_7134f0;
        break;
    case 14:
    case 15:
        groups = g_5e6ae0;
        tex = g_713570;
        break;
    }
    if (g_85a714)
    {
        groups = g_7147a8;
        tex = g_85a730;
        if (g_85a714 != e->player + 1)
            return;
    }
    FUN_409ef0();
    int i;
    for (i = 0; i < mesh->count; i++, part++)
    {
        Mat_m3ei *m = obj->FUN_4f1ec0(part->key);
        if (m)
        {
        if (groups)
        {
            int *idx = &mesh->indices[part->first];
            if (tex)
                g_85a7b8[e->player][i].FUN_5222f0(&tex[*idx]);
            int n = k;
            int j;
            for (j = 0; j < part->count; j++, idx++, n++)
                FUN_514ec0(obj, groups[*idx], &g_857900[n]);
            g_85a7b8[e->player][i].FUN_522360(&g_7136d0[k]);
            k = n;
        }
        else
            g_85a7b8[e->player][i].FUN_522360(0);
        FUN_40a170(m);
        if ((1 << e->player) & g_85a710)
            g_85a7b8[e->player][i].FUN_522810();
        g_85a7b8[e->player][i].FUN_522340(&g_85a720);
        g_85a7b8[e->player][i].FUN_522620();
        }
    }
    g_85a710 &= ~(1 << e->player);
    FUN_40a010();
}
KEEP_FUNCTION(FUN_515040)
