// Game functions from 0x4b99e0 upwards (fifty-ninth batch).
#include "matching.h"

struct Pad_m3bg
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual int v14();
};
extern Pad_m3bg *g_8606d4[];

struct Text_m3bg
{
    char pad[4];
};
void FUN_48ca40(Text_m3bg *, const char *, ...);
const char *FUN_465eb0(int);

struct Screen_4d6ea0
{
    char pad0[0x9bc];
    Text_m3bg text;
    char pad9c0[0x1c6c - 0x9c0];
    int step;
    char pad1c70[0x1d68 - 0x1c70];
    int mode;
    char pad1d6c[4];
    int pad;
    char pad1d74[4];
    int action;

    int FUN_4d6790(int);
    void FUN_4d6ea0();
};

// NONMATCHING: message id computed in eax with mode in ecx in the EXE
void Screen_4d6ea0::FUN_4d6ea0()
{
    switch (step)
    {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (pad != -1 && mode == 1)
        {
            FUN_48ca40(&text, FUN_465eb0(0x4a5), FUN_4d6790(g_8606d4[pad]->v14()));
            return;
        }
        if (mode > 1)
        {
            switch (action)
            {
            case 0:
                FUN_48ca40(&text, FUN_465eb0(0x4a7 + (mode != 2)));
                return;
            case 1:
                FUN_48ca40(&text, FUN_465eb0(0x4a9 + (mode != 2)));
                return;
            case 2:
                FUN_48ca40(&text, FUN_465eb0(0x4ab + (mode == 2)));
                return;
            case 3:
                FUN_48ca40(&text, FUN_465eb0(0x4ad + (mode != 2)));
                return;
            case 5:
                FUN_48ca40(&text, FUN_465eb0(0x4af + (mode == 2)));
                return;
            case 4:
                FUN_48ca40(&text, FUN_465eb0(0x4b1 + (mode != 2)));
                return;
            }
            FUN_48ca40(&text, FUN_465eb0(0x4a7));
            return;
        }
        FUN_48ca40(&text, FUN_465eb0(0x4a2));
        return;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        if (pad != -1)
            FUN_48ca40(&text, FUN_465eb0(0x4a6));
        else
            FUN_48ca40(&text, FUN_465eb0(0x4a3));
        return;
    case 16:
        FUN_48ca40(&text, FUN_465eb0(0x4a4));
        return;
    }
    FUN_48ca40(&text, FUN_465eb0(0x4a1));
}
KEEP_METHOD(void, Screen_4d6ea0, FUN_4d6ea0, ())
