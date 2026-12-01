#include "matching.h"

struct Save_481180
{
    int magic;
    char pad4[0xc - 4];
    int count;
    char pad10[0x2b - 0x10];
    char code[4];
    signed char course;
    unsigned char lane;
    char pad31[0xfd4 - 0x31];
};

extern char *g_81373c;
extern Save_481180 *g_81373c_s;
void FUN_47ee70(int *);
int FUN_450780();
void FUN_480df0(int, unsigned char);
void FUN_481100();
int FUN_4167f0();

__forceinline void SetCode_481180(Save_481180 *s, const char *code)
{
    s->code[0] = code[0];
    s->code[1] = code[1];
    s->code[2] = code[2];
    s->code[3] = code[3];
}

// NONMATCHING: the EXE materialises the save pointer in edi for the code copy
void FUN_481180(char *code)
{
    int done[15];
    FUN_47ee70(done);
    for (int i = 0; i <= FUN_450780(); i++)
    {
        Save_481180 *s = (Save_481180 *)(g_81373c + i * 0xfd4);
        SetCode_481180(s, code);
        if (!done[i])
            FUN_480df0(s->course, s->lane);
    }
    Save_481180 *cur = (Save_481180 *)(g_81373c + FUN_450780() * 0xfd4);
    if (cur->count > 0 && cur->magic == 0x544f4851)
        FUN_481100();
    FUN_4167f0();
}

KEEP_FUNCTION(FUN_481180)

struct Obj_442cb0
{
    virtual void v0();
    virtual void v1();
    virtual int v2();
};

struct Game_442cb0
{
    char pad[0x280];
    Obj_442cb0 *stack[0x81];
    int depth;
    Obj_442cb0 *top;
    char b48c;
    char pad48d[3];
    Obj_442cb0 *menu;
    char b494;
    char pad495[3];
    Obj_442cb0 *dialog;
    char pad49c[0x518 - 0x49c];
    int busy;

    int FUN_442cb0(int *layer);
};

struct Net_7d68ac
{
    char pad[5];
    char online;
    char pad6[2];
    char pending;
};

extern Net_7d68ac *g_7d68ac_n442cb0;
void FUN_4ee930();

int Game_442cb0::FUN_442cb0(int *layer)
{
    *layer = -1;
    int r = 0;
    if (busy > 0)
    {
        *layer = 3;
        r = dialog->v2();
    }
    else if (b494)
    {
        *layer = 2;
        r = menu->v2();
    }
    else if (b48c)
    {
        *layer = 1;
        r = top->v2();
    }
    else if (depth > 0)
    {
        *layer = 0;
        r = stack[depth]->v2();
    }
    if (!b494 && g_7d68ac_n442cb0 && g_7d68ac_n442cb0->online && g_7d68ac_n442cb0->pending)
    {
        FUN_4ee930();
        g_7d68ac_n442cb0->pending = 0;
        r = 5;
    }
    return r;
}

KEEP_METHOD(int, Game_442cb0, FUN_442cb0, (int *))
