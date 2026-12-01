// DirectInput keyboard device.
#include "matching.h"
#include <string.h>

struct Guid_403990
{
    unsigned int d1;
    unsigned short d2;
    unsigned short d3;
    unsigned char d4[8];
};

struct InputDevice_403990
{
    virtual long __stdcall QueryInterface(const Guid_403990 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCapabilities(void *);
    virtual long __stdcall EnumObjects(void *, void *, unsigned int);
    virtual long __stdcall GetProperty(const Guid_403990 &, void *);
    virtual long __stdcall SetProperty(const Guid_403990 &, const void *);
    virtual long __stdcall Acquire();
    virtual long __stdcall Unacquire();
    virtual long __stdcall GetDeviceState(unsigned int, void *);
    virtual long __stdcall GetDeviceData(unsigned int, void *, unsigned int *, unsigned int);
    virtual long __stdcall SetDataFormat(const void *);
    virtual long __stdcall SetEventNotification(void *);
    virtual long __stdcall SetCooperativeLevel(void *, unsigned int);
};

struct DirectInput_403990
{
    virtual long __stdcall QueryInterface(const Guid_403990 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall CreateDevice(const Guid_403990 &, InputDevice_403990 **, void *);
};

extern DirectInput_403990 *g_8606e8_di;
extern void *g_8a8c88;
extern const Guid_403990 g_59672c;
extern const char g_596714[];
extern int g_78026c;

struct Game_443060
{
    char FUN_443060();
};
Game_443060 *FUN_4035f0_m4();

struct Keyboard_403800
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual char v3(int);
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
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual char v18();
    virtual void v19();

    char b4;
    char pad5[3];
    long hr;
    InputDevice_403990 *device;
    char pad10[0x3c];
    int pressed;
    int pressedPrev;
    char pad54[0x1c];
    int map[16];
    int keys[16];
    int keysPrev[16];
    char pad130[0xa0];
    unsigned char cur[256];
    unsigned char prev[256];
    int map2[16];

    bool FUN_403990();
    bool FUN_4037d0();
    bool FUN_403800();
    void FUN_402340();

    char KeyDown(unsigned char key)
    {
        if (!b4)
            return 0;
        return cur[key] >> 7;
    }
};

bool Keyboard_403800::FUN_403990()
{
    void *wnd = g_8a8c88;
    b4 = 0;
    if (!wnd)
        return false;
    hr = g_8606e8_di->CreateDevice(g_59672c, &device, 0);
    if (hr < 0)
    {
        if (g_8606e8_di && device && v3(0))
        {
            device->Release();
            device = 0;
        }
        b4 = 0;
        return false;
    }
    hr = device->SetDataFormat(g_596714);
    if (hr < 0)
    {
        FUN_402340();
        return false;
    }
    hr = device->SetCooperativeLevel(g_8a8c88, 6);
    if (hr < 0)
    {
        FUN_402340();
        return false;
    }
    b4 = 1;
    return true;
}

bool Keyboard_403800::FUN_4037d0()
{
    return FUN_403990();
}

// NONMATCHING: EXE keeps a separate return-false epilogue after the v3 test and stores hr after the pops
bool Keyboard_403800::FUN_403800()
{
    int i;
    if (!b4 && (!v18() || !b4))
        return false;
    memcpy(prev, cur, sizeof(cur));
    hr = device->GetDeviceState(0x100, cur);
    if (hr < 0)
    {
        if (v3(1) && hr == 0x8007001e)
        {
            v19();
            v18();
            if (FUN_403990())
                hr = device->GetDeviceState(0x100, cur);
        }
        return false;
    }
    for (i = 0; i < 16; i++)
    {
        keysPrev[i] = keys[i];
        keys[i] = 0;
    }
    pressedPrev = pressed;
    pressed = 0;
    for (i = 0; i < 16; i++)
    {
        if (!FUN_4035f0_m4()->FUN_443060() && g_78026c == 16)
            keys[i] = KeyDown(map2[i]) != 0;
        else
            keys[i] = KeyDown(map[i]) != 0;
        if (keys[i])
        {
            keys[i] = 0xff;
            pressed |= 1 << i;
        }
    }
    return true;
}

KEEP_METHOD(bool, Keyboard_403800, FUN_4037d0, ())
KEEP_METHOD(bool, Keyboard_403800, FUN_403800, ())
