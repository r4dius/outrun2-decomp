// Game functions from 0x4b99e0 upwards (sixty-eighth batch).
#include "matching.h"
#include <stdio.h>

struct List_m3bp
{
    int sel;

    void FUN_4ed250();
    void FUN_4ed2a0();
};

struct Box_m3bp
{
    int FUN_4df7b0(int);
    void FUN_4df6c0(char *);
};

struct Lobby_m3bp_83612c
{
    void FUN_4942b0();
};
extern Lobby_m3bp_83612c g_83612c;
extern char g_7c205c[][16];
extern char g_7d68ca;
extern int g_7d68d8;
int FUN_4164d0();
const char *FUN_465eb0(int);

struct Screen_4df8e0
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual int v5(int);

    int next;
    char pad8[0x34 - 8];
    List_m3bp list;
    char pad38[0x1324 - 0x38];
    Box_m3bp box;
    char pad1325[0x2610 - 0x1325];
    char text[0x100];
    char busy;
    char pad2711[3];
    int phase;
    char asking;

    void FUN_4df6a0();
    int FUN_4df660();
    int FUN_4df8e0();
};

// NONMATCHING: name address computed in ecx instead of eax
int Screen_4df8e0::FUN_4df8e0()
{
    int key;
    if (busy)
    {
        if (phase == 0)
        {
            phase = 1;
            return FUN_4df660();
        }
        if (phase == 1)
        {
            if (FUN_4164d0())
            {
                busy = 0;
                next = 0x16;
                phase = 4;
                return 4;
            }
            next = 0x16;
            phase = 4;
        }
        else
        {
            busy = 0;
            return phase;
        }
    }
    key = v5(1);
    if (asking)
    {
        switch (box.FUN_4df7b0(key))
        {
        case 1:
            asking = 0;
            if (g_7d68ca)
            {
                FUN_4df6a0();
                phase = 1;
                return FUN_4df660();
            }
            g_7d68d8 = 2;
            g_83612c.FUN_4942b0();
            FUN_4df6a0();
            phase = 0;
            return 0;
        case 2:
            asking = 0;
            return 0;
        }
        return 0;
    }
    switch (key)
    {
    case 0:
        sprintf(text, FUN_465eb0(0x46c), &g_7c205c[list.sel][0]);
        box.FUN_4df6c0(text);
        asking = 1;
        break;
    case 1:
        next = 0x16;
        phase = 4;
        FUN_4df6a0();
        break;
    case 2:
        list.FUN_4ed250();
        break;
    case 4:
        list.FUN_4ed2a0();
        break;
    }
    return 0;
}
KEEP_METHOD(int, Screen_4df8e0, FUN_4df8e0, ())
