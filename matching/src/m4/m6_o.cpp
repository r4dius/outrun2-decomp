// Spark effects and replay file names.
#include "matching.h"
#include <stdio.h>

struct Vec2_45b860
{
    float x;
    float y;
};

struct Spark_7f2038
{
    int active;
    int f4;
    int f8;
    Vec2_45b860 pos;
    Vec2_45b860 vel;
    Vec2_45b860 origin;
    int f24;
    int kind;
    int type;
    float size;
    short colour;
    short pad36;
};

extern Spark_7f2038 g_7f2038_sparks[16];
extern int g_7f8b24;
extern int g_7f8b20;

// NONMATCHING: LTCG gives pos/vel other registers until the caller 45fb80 is written (EXE: edi/esi, kind in ebp)
void FUN_45b860(const Vec2_45b860 *pos, const Vec2_45b860 *vel, int kind, int type, float size, short colour)
{
    int i = g_7f8b24;
    int tries;
    for (tries = 0; tries < 16; tries++)
    {
        Spark_7f2038 *s = &g_7f2038_sparks[i];
        i++;
        if (i == 16)
            i = 0;
        if (!s->active)
        {
            float px = pos->x;
            float py = pos->y;
            float vx = vel->x;
            float vy = vel->y;
            g_7f8b24 = i;
            g_7f8b20++;
            s->active = 1;
            s->f4 = 0;
            s->f8 = 0;
            s->pos.x = px;
            s->pos.y = py;
            if (!kind)
            {
                s->origin.x = 280.0f;
                s->origin.y = 0.0f;
            }
            else
            {
                s->origin.x = px;
                s->origin.y = py;
            }
            s->vel.x = vx;
            s->vel.y = vy;
            s->f24 = -1;
            s->kind = kind;
            s->size = size;
            if (type < 7)
                s->type = type;
            else
                s->type = 6;
            s->colour = colour;
            return;
        }
    }
    g_7f8b24 = i;
}

extern char g_810444;
extern char g_80fb45;
extern char g_810450;
extern char g_813738;
extern char g_80fb44;
extern char g_813730;
extern int g_813734;
extern const char *g_64e888[];
extern const char *g_64e87c[];
int FUN_43f960();

void FUN_480130(char *name, int course, char id, char flags, char def, int key)
{
    int cvt;
    int season;
    const char *suffix;
    const char *car;
    const char *ver;
    const char *dir;
    if (def == 1 && key > 0)
        course = 0;
    cvt = 0;
    if (FUN_43f960() && key >= 10 && key <= 14)
        cvt = 1;
    season = 0;
    if (!g_810444 || g_810444 == 2)
        season = 1;
    g_80fb45 = (char)course;
    g_810450 = (char)key;
    g_813738 = id;
    g_80fb44 = flags;
    g_813730 = (char)season;
    g_813734 = cvt;
    suffix = cvt ? "r" : "";
    car = !def ? g_64e888[id] : "";
    ver = season ? "cvt" : "old";
    dir = !def ? "\\RecordData" : "\\Media";
    sprintf(name, "%s\\gc_default_%s_%s%s_%02d_%d%s.rec", dir, ver, g_64e87c[course], car, key, flags, suffix);
}
