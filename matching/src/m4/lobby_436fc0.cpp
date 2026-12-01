// Network lobby: race result submission.
#include "matching.h"

struct Inner_48f8e0
{
    int value;
    int a4;
    int a8;

    void FUN_48f8e0();
};

struct Conn_4373e0
{
    void FUN_525f80();
};

struct Board_493db0
{
    char pad0[0x14];
    int ready;

    char FUN_493db0(int score);
};
extern Board_493db0 g_65f0c0;

struct Mgr_4940d0
{
    void FUN_4940d0();
};

struct Players_436fc0
{
    int pad0;
    Inner_48f8e0 task;
    char pad10[0x10];
    Conn_4373e0 *c20;
    char pad24[0x10];
    int mode;
    int timer;
};
extern Players_436fc0 g_98aaa0;
extern int g_98ab20;
extern int g_98ab24;

struct UserId_437110
{
    int lo;
    int hi;
};

struct Entry_437110
{
    UserId_437110 id;
    char pad8[0x28];
};
extern Entry_437110 g_989340[];
extern int g_98a5f0;

struct Global_98a708b
{
    int pad0;
    Inner_48f8e0 task;
    int pad10;
    int state;
    Conn_4373e0 *c18;
    char pad1c[8];
    Conn_4373e0 *c24;
    Conn_4373e0 *c28;
    Conn_4373e0 *c2c;
    char pad30[8];
    int f38;
    int f3c;
    UserId_437110 ids[100];
    int idCount;
    int score;
    int first;
    int count;
    int results[7];
    int f38c;
    int pad390;
    char local;
    char pad395;
    char sent;

    void FUN_436fc0(int, int, int, int, int, int, int, int, int);
    void FUN_437110(int, int, int, int, int, int);
};

void Global_98a708b::FUN_436fc0(int score, int r1, int r2, int r3, int r4, int r5, int r6, int time, int isLocal)
{
    if (c18)
    {
        c18->FUN_525f80();
        c18 = 0;
    }
    this->score = score;
    results[0] = r1;
    results[1] = r2;
    results[2] = r3;
    results[3] = r4;
    results[4] = r5;
    results[5] = r6;
    results[6] = time;
    local = (char)isLocal;
    if (g_65f0c0.FUN_493db0(score))
    {
        if (!g_65f0c0.ready)
        {
            g_98aaa0.mode = 0;
            if (g_98aaa0.c20)
            {
                g_98aaa0.c20->FUN_525f80();
                g_98aaa0.c20 = 0;
            }
            g_98aaa0.timer = 0;
            g_98aaa0.task.FUN_48f8e0();
            g_98aaa0.task.value = 1;
            return;
        }
        ((Mgr_4940d0 *)&g_65f0c0)->FUN_4940d0();
        sent = 1;
        FUN_437110(2, this->score, g_98ab20, g_98ab24, 0, 1);
        return;
    }
    state = 7;
    f38c = 0;
    if (!local)
    {
        task.FUN_48f8e0();
        task.value = 1;
    }
}
KEEP_METHOD(void, Global_98a708b, FUN_436fc0, (int, int, int, int, int, int, int, int, int))

// NONMATCHING: the EXE reloads the range members around the local id copy
void Global_98a708b::FUN_437110(int mode, int score, int a3, int a4, int first, int count)
{
    state = mode;
    if (c28)
    {
        c28->FUN_525f80();
        c28 = 0;
    }
    if (c24)
    {
        c24->FUN_525f80();
        c24 = 0;
    }
    if (c2c)
    {
        c2c->FUN_525f80();
        c2c = 0;
    }
    this->score = score;
    f38 = a3;
    f3c = a4;
    this->first = first;
    this->count = count;
    if (state == 4)
    {
        int n = 0;
        if (first == 1)
        {
            ids[n].lo = g_98ab20;
            ids[n].hi = g_98ab24;
            this->count = this->count - 1;
            n = 1;
        }
        for (int i = this->first - 1; i < this->first + this->count - 1; i++)
        {
            if (i < g_98a5f0)
            {
                ids[n] = g_989340[i].id;
                n++;
            }
        }
        idCount = n;
    }
    f38c = 0;
}
KEEP_METHOD(void, Global_98a708b, FUN_437110, (int, int, int, int, int, int))
