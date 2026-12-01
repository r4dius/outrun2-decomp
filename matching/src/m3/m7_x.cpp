// Game functions of the m7 share (twenty-fourth batch: key bindings page).
#include "matching.h"
#include <stdio.h>

const char *FUN_465eb0(int);

// ---------------------------------------------------------------- 4d6a60

struct DevInfo_4d6a60
{
    unsigned long size;
    char guids[0x24];
    char instance[0x104];
    char product[0x104];
    char pad[0x244 - 0x12c - 0x104];
};

struct DInputDev_4d6a60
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
    virtual void v14();
    virtual long __stdcall GetDeviceInfo(DevInfo_4d6a60 *);
};

struct Pad_4d6a60
{
    char pad[0xc];
    DInputDev_4d6a60 *dev;

    int FUN_4024a0(int);
};

struct Box_4d6a60
{
    float FUN_48cae0();
    int FUN_48ca90();
};

struct List_4d6a60
{
    int sel;

    void FUN_4ed3e0();
};

struct Slider_4d6a60
{
    void FUN_446430(int);
    void FUN_4469c0();
};

extern Pad_4d6a60 *g_8606d4[];
extern int g_692b30;
extern float g_692bec;
extern int g_95aec4;
extern char g_84b100[];
extern const char g_5ccbe0[];
extern const char g_626468[];
void FUN_42ca60(int);
void FUN_42ccb0(int);
void FUN_42cca0(unsigned int);
void FUN_42cc00(int, int);
int FUN_404020();
void FUN_445d40(int, int, int, int, int, float);
void FUN_42ce70(int, const char *, ...);

struct Keys_4d6a60
{
    char pad0[0x9bc];
    Box_4d6a60 box;
    char pad9bd[0x1c6c - 0x9bd];
    List_4d6a60 list;
    char pad1c70[0x1ca8 - 0x1c70];
    Slider_4d6a60 slider;
    char pad1ca9[0x1d68 - 0x1ca9];
    int rows;
    int dev;
    char pad1d70[0x1d84 - 0x1d70];
    int axis;

    const char *FUN_4d6790(int);
    const char *FUN_4d6900(int, Pad_4d6a60 *);
    void FUN_4d6a60();
};

// NONMATCHING: 0.83: the row counter lives on the stack in our build (EXE keeps it in ebx, box pointer not cached) and the frame is 4 bytes larger; switch, divisor (6553) and calls are right
void Keys_4d6a60::FUN_4d6a60()
{
    char noDev;
    int i;
    float yy;
    DevInfo_4d6a60 di;
    int row = 0;
    Pad_4d6a60 *pad = 0;
    noDev = 0;
    list.FUN_4ed3e0();
    if (dev == -1)
        noDev = 1;
    di.size = 0x244;
    if (!noDev)
    {
        pad = g_8606d4[dev];
        if (pad->dev->GetDeviceInfo(&di) < 0)
            noDev = 1;
    }
    for (i = 0; i < 17; i++)
    {
        const char *s = 0;
        FUN_42ca60(9);
        FUN_42ccb0(g_692b30);
        FUN_42cca0(0xff3f474a);
        yy = (float)row * 17.0f;
        FUN_42cc00((int)g_692bec, (int)((float)((int)box.FUN_48cae0() + 0x2c) + yy));
        if (noDev)
        {
            if (i == 0)
                s = FUN_465eb0(0x497);
            else
                s = FUN_465eb0(0x496);
        }
        else
        {
            switch (i)
            {
            case 0:
                g_84b100[0] = 0;
                if (FUN_404020() == dev)
                {
                    sprintf(g_84b100, g_5ccbe0, di.product);
                    s = g_84b100;
                }
                else
                    s = di.product;
                FUN_445d40(dev, g_95aec4, (int)g_692bec, (int)((float)((int)box.FUN_48cae0() + 0x2c) + yy),
                           box.FUN_48ca90() / 2, (float)g_692b30);
                break;
            case 1:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6790(pad->FUN_4024a0(0));
                break;
            case 2:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6790(pad->FUN_4024a0(1));
                break;
            case 3:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6790(pad->FUN_4024a0(2));
                break;
            case 4:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6790(pad->FUN_4024a0(3));
                break;
            case 5:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6790(pad->FUN_4024a0(5));
                break;
            case 6:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6790(pad->FUN_4024a0(4));
                break;
            case 7:
                if (dev == g_95aec4 - 1)
                    s = FUN_4d6900(4, pad);
                break;
            case 8:
                if (dev == g_95aec4 - 1)
                    s = FUN_4d6900(5, pad);
                break;
            case 9:
                s = FUN_4d6900(0, pad);
                break;
            case 10:
                s = FUN_4d6900(1, pad);
                break;
            case 11:
                s = FUN_4d6900(2, pad);
                break;
            case 12:
                s = FUN_4d6900(3, pad);
                break;
            case 13:
                if (dev != g_95aec4 - 1)
                    s = FUN_4d6900(8, pad);
                break;
            case 14:
                s = FUN_4d6900(6, pad);
                break;
            case 15:
                s = FUN_4d6900(7, pad);
                break;
            }
        }
        if (rows > 1 && list.sel == i)
        {
            slider.FUN_446430((axis + 0x7fff) / 6553);
            slider.FUN_4469c0();
        }
        else
        {
            if (!s)
                continue;
            FUN_42ce70((int)((double)(box.FUN_48ca90() / 2) * 0.8), g_626468, s);
        }
        row++;
    }
}
KEEP_METHOD(void, Keys_4d6a60, FUN_4d6a60, ())
