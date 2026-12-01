// Game functions of the m3 share (batch en).
#include "matching.h"

struct Vec3_m3en
{
    float x, y, z;
};

struct Node_m3en
{
    int f0;
    int f4;
    Vec3_m3en pos;
};

struct Route_m3en
{
    int id;
    Node_m3en *nodes;
};

struct Cam_m3en
{
    char pad[0x98];
    int f98;
};

struct Obj_m3en
{
    char pad[0x14];
    Vec3_m3en pos;
};

struct Table_m3en;

extern Route_m3en *g_8572d8;
extern unsigned int g_8572dc;
extern Table_m3en g_8572c4;
extern Cam_m3en *g_79f574;
extern float g_8572e0;
extern Node_m3en *g_8572e4;
extern Node_m3en *g_8572e8;

unsigned int FUN_4f1210(Node_m3en *, Table_m3en *);
void *FUN_44bea0();
void FUN_409f90(void *);
void FUN_40a240();
void FUN_40a7d0(Vec3_m3en *, const Vec3_m3en *);
void FUN_40a010();
float FUN_40f140(const Vec3_m3en *, const Vec3_m3en *);

// NONMATCHING: the EXE spills the distance into the dead obj argument slot (frame 0x28), ours gives it a local (0x2c); node IV is biased by +0xc in the EXE
Vec3_m3en FUN_513240(int id, Obj_m3en *obj)
{
    Vec3_m3en res;
    res.x = 0.0f;
    res.y = 0.0f;
    res.z = 0.0f;
    Route_m3en *route = 0;
    unsigned int i;
    for (i = 0; i < g_8572dc; i++)
    {
        if (id == g_8572d8[i].id)
        {
            route = &g_8572d8[i];
            break;
        }
    }
    if (!route)
    {
        g_79f574->f98 = 0;
        return res;
    }
    Node_m3en *node = route->nodes;
    Node_m3en *found = 0;
    float best = 3.402823466e+38f;
    unsigned int n = FUN_4f1210(node, &g_8572c4);
    unsigned int j;
    for (j = 0; j < n; j++, node++)
    {
        Vec3_m3en np;
        np.x = node->pos.x;
        np.y = node->pos.y;
        np.z = node->pos.z;
        Vec3_m3en op = obj->pos;
        FUN_409f90(FUN_44bea0());
        FUN_40a240();
        FUN_40a7d0(&op, &op);
        FUN_40a010();
        float d = FUN_40f140(&np, &op);
        if (best > d)
        {
            best = d;
            found = node;
        }
    }
    if (found)
    {
        Node_m3en *cur = g_8572e8;
        if (!cur)
        {
            res.x = found->pos.x;
            res.y = found->pos.y;
            res.z = found->pos.z;
            g_8572e4 = found;
            g_8572e8 = found;
        }
        else if (cur != found)
        {
            g_8572e0 = 1.0f;
            res.x = cur->pos.x;
            res.y = cur->pos.y;
            res.z = cur->pos.z;
            g_8572e4 = cur;
            g_8572e8 = found;
        }
        else
        {
            float t = g_8572e0;
            if (t < 1.0f)
            {
                t += 1.0f / 60.0f;
                if (0.0f > t)
                    t = 0.0f;
                else if (t > 1.0f)
                    t = 1.0f;
                g_8572e0 = t;
            }
            Node_m3en *prev = g_8572e4;
            res.x = (cur->pos.x - prev->pos.x) * t + prev->pos.x;
            res.y = (cur->pos.y - prev->pos.y) * t + prev->pos.y;
            res.z = (cur->pos.z - prev->pos.z) * t + prev->pos.z;
        }
    }
    return res;
}
KEEP_FUNCTION(FUN_513240)
