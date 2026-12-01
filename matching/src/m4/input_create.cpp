// flags: /O2 /Ob1 /GL /Gy
// DirectInput device objects: constructors and device creation.
#include "matching.h"
#include <string.h>
#include <stdlib.h>

struct Guid_403de0
{
    unsigned int d1;
    unsigned short d2;
    unsigned short d3;
    unsigned char d4[8];
};

struct DeviceInstance_403ef0
{
    unsigned int dwSize;
    Guid_403de0 guidInstance;
    Guid_403de0 guidProduct;
};

typedef int(__stdcall *EnumCallback_403de0)(const DeviceInstance_403ef0 *, void *);

struct InputDevice_402300
{
    virtual long __stdcall QueryInterface(const Guid_403de0 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

struct DirectInput_403de0
{
    virtual long __stdcall QueryInterface(const Guid_403de0 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall CreateDevice(const Guid_403de0 &, void **, void *);
    virtual long __stdcall EnumDevices(unsigned int, EnumCallback_403de0, void *, unsigned int);
};

struct Range_402220
{
    int min;
    int max;
};

struct Device_402220
{
    Device_402220();
    virtual ~Device_402220();
    virtual bool Create(Guid_403de0 guid, const char *name, int flags);
    virtual void v2();
    virtual bool Release(bool force) = 0;
    virtual void v4();
    virtual void Configure(const char *name, int flags);
    void FUN_402340();
    void FUN_402370();
    unsigned char FUN_402380(bool poll);

    char b4;
    char b5;
    int f8;
    InputDevice_402300 *device;
    char pad10[0x3c];
    int f4c;
    int f50;
    int map[7];
    int ids[16];
    int a[16];
    int b[16];
    int c[16];
    Range_402220 range[8];
    int r1[4];
    int r2[4];
};

Device_402220::Device_402220()
{
    f8 = 0;
    b4 = 0;
    b5 = 1;
    device = 0;
    f4c = 0;
    f50 = 0;
    for (int i = 0; i < 16; i++)
    {
        ids[i] = i;
        a[i] = 0;
        b[i] = 0;
        c[i] = 0;
    }
    r1[3] = 0;
    r1[2] = 0;
    r1[1] = 0;
    r1[0] = 0;
    r2[3] = 0;
    r2[2] = 0;
    r2[1] = 0;
    r2[0] = 0;
    map[0] = 8;
    map[1] = 8;
    map[2] = 8;
    map[3] = 8;
    map[4] = 8;
    map[5] = 8;
    map[6] = 8;
}

extern DirectInput_403de0 *g_8606e8;

inline Device_402220::~Device_402220()
{
    if (g_8606e8 && device && Release(false))
    {
        device->Release();
        device = 0;
    }
    b4 = 0;
}

extern int g_738b48[16];
extern int g_8605e0[6];

struct JoyState_402640
{
    int lX;
    int lY;
    int lZ;
    int lRx;
    int lRy;
    int lRz;
    int slider[2];
    unsigned int pov[4];
    unsigned char buttons[32];
};

struct Joystick_402640 : Device_402220
{
    Joystick_402640();
    virtual bool Release(bool force);
    int PressedButton();
    int Axis(int i);
    void FUN_4033b0(int action);
    int FUN_4034a0();
    int FUN_403560();
    void FUN_403080();
    int FUN_4030c0(int axis);

    char b1d0;
    int s1[20];
    int s2[20];
    JoyState_402640 state;
};

Joystick_402640::Joystick_402640()
{
    map[0] = 8;
    map[1] = 8;
    map[2] = 2;
    map[3] = 0;
    map[4] = 4;
    map[5] = 1;
    map[6] = 3;
    for (int i = 0; i < 16; i++)
        ids[i] = g_738b48[i];
    memset(s1, 0, sizeof(s1));
    memset(s2, 0, sizeof(s2));
    memset(&state, 0, sizeof(state));
    memset(g_8605e0, 0, sizeof(g_8605e0));
    for (int k = 0; k < 8; k++)
    {
        range[k].min = -0x8000;
        range[k].max = 0x7fff;
    }
    b1d0 = 1;
}

struct Keyboard_403660 : Device_402220
{
    Keyboard_403660();
    virtual bool Release(bool force);

    int FUN_403c30();
    bool FUN_403c60(int a, int b, int c);

    signed char keys[256];
    signed char prev[256];
    int keyIds[16];
};

Keyboard_403660::Keyboard_403660()
{
    memset(keys, 0, sizeof(keys));
    memset(prev, 0, sizeof(prev));
}

extern Device_402220 *g_8606d4[];
extern int g_95aec4;
extern int g_7398d4;
extern void *g_8a8cd8;
extern const Guid_403de0 g_5967cc;
extern const Guid_403de0 g_59672c;
extern const char g_61e678[];
extern const char g_61e6b8[];
long __stdcall FUN_43a6e0(void *instance, unsigned int version, const Guid_403de0 &iid, void **out, void *outer);

int __stdcall FUN_403ef0(const DeviceInstance_403ef0 *instance, void *context)
{
    if (!g_8606d4[g_95aec4])
        g_8606d4[g_95aec4] = new Joystick_402640;
    if (!g_8606d4[g_95aec4]->Create(instance->guidInstance, 0, 0))
    {
        if (g_8606d4[g_95aec4])
            delete g_8606d4[g_95aec4];
        g_8606d4[g_95aec4] = 0;
        return 1;
    }
    g_95aec4++;
    return g_95aec4 < 4;
}

void FUN_403de0()
{
    if (FUN_43a6e0(g_8a8cd8, 0x800, g_5967cc, (void **)&g_8606e8, 0) < 0)
        return;
    if (g_8606e8->EnumDevices(4, FUN_403ef0, 0, 1) < 0)
    {
        if (g_8606e8)
        {
            g_8606e8->Release();
            g_8606e8 = 0;
        }
        return;
    }
    if (g_95aec4 > 0)
        g_7398d4 = 0;
    if (!g_8606d4[g_95aec4] && g_95aec4 < 5)
    {
        g_8606d4[g_95aec4] = new Keyboard_403660;
        g_8606d4[g_95aec4]->Create(g_59672c, g_61e678, 0);
        g_8606d4[g_95aec4]->Configure(g_61e6b8, 0);
        g_95aec4++;
    }
}

void FUN_402450(int slot, Device_402220 *d, int button)
{
    if (slot >= 0 && slot < 16)
    {
        for (int i = 0; i < 16; i++)
        {
            if (d->ids[i] == button)
                d->ids[i] = d->ids[slot];
        }
        d->ids[slot] = button;
    }
}

inline int Joystick_402640::PressedButton()
{
    for (int i = 0; i < 32; i++)
    {
        if (state.buttons[i] > 30)
            return i;
    }
    return -1;
}

void Joystick_402640::FUN_4033b0(int action)
{
    int button = PressedButton();
    if (button == -1)
        return;
    switch (action)
    {
    case 0:
        FUN_402450(7, this, button);
        break;
    case 1:
        FUN_402450(6, this, button);
        break;
    case 2:
        FUN_402450(0, this, button);
        break;
    case 3:
        FUN_402450(1, this, button);
        break;
    case 4:
        FUN_402450(10, this, button);
        break;
    case 5:
        FUN_402450(11, this, button);
        break;
    case 6:
        FUN_402450(2, this, button);
        break;
    case 7:
        FUN_402450(3, this, button);
        break;
    case 8:
        FUN_402450(12, this, button);
        break;
    default:
        FUN_402450(16, this, button);
        break;
    }
}
KEEP_METHOD(void, Joystick_402640, FUN_4033b0, (int))

__forceinline int Joystick_402640::Axis(int i)
{
    switch (i)
    {
    case 0:
        return state.lX;
    case 1:
        return state.lY;
    case 2:
        return state.lZ;
    case 3:
        return state.lRx;
    case 4:
        return state.lRy;
    case 5:
        return state.lRz;
    case 6:
        return state.slider[0];
    case 7:
        return state.slider[1];
    }
    return 0;
}

int Joystick_402640::FUN_4034a0()
{
    int best = -65535;
    int index = -1;
    for (int i = 0; i < 8; i++)
    {
        int v = abs(Axis(i));
        if (v >= 12287.625f && v >= best)
        {
            best = v;
            index = i;
        }
    }
    if (best < 0 || index == -1)
        return 8;
    return index;
}
KEEP_METHOD(int, Joystick_402640, FUN_4034a0, ())

int Joystick_402640::FUN_403560()
{
    int found = -1;
    for (int i = 0; i < 32; i++)
    {
        if (state.buttons[i] > 30)
        {
            found = i;
            break;
        }
    }
    return found;
}
KEEP_METHOD(int, Joystick_402640, FUN_403560, ())

void FUN_403bd0(int slot, Keyboard_403660 *k, int key)
{
    if (slot >= 0 && slot < 16)
    {
        for (int i = 0; i < 16; i++)
        {
            if (k->keyIds[i] == key)
                k->keyIds[i] = k->keyIds[slot];
        }
        k->keyIds[slot] = key;
    }
}

int Keyboard_403660::FUN_403c30()
{
    int found = -1;
    for (int i = 0; i < 256; i++)
    {
        if (keys[i] != prev[i] && (keys[i] & 0x80))
        {
            found = i;
            break;
        }
    }
    return found;
}
KEEP_METHOD(int, Keyboard_403660, FUN_403c30, ())

void Device_402220::FUN_402340()
{
    if (g_8606e8 && device && Release(false))
    {
        device->Release();
        device = 0;
    }
    b4 = 0;
}
KEEP_METHOD(void, Device_402220, FUN_402340, ())

struct DeviceCalls_402370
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
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void Reacquire();
    virtual void Unacquire();
};

void Device_402220::FUN_402370()
{
    ((DeviceCalls_402370 *)this)->Unacquire();
    ((DeviceCalls_402370 *)this)->Reacquire();
}
KEEP_METHOD(void, Device_402220, FUN_402370, ())

struct InputDeviceCalls_402380
{
    virtual long __stdcall QueryInterface(const Guid_403de0 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCapabilities(void *);
    virtual long __stdcall EnumObjects(void *, void *, unsigned long);
    virtual long __stdcall GetProperty(const Guid_403de0 &, void *);
    virtual long __stdcall SetProperty(const Guid_403de0 &, const void *);
    virtual long __stdcall Acquire();
    virtual long __stdcall Unacquire();
};

unsigned char Device_402220::FUN_402380(bool poll)
{
    if (!device)
        return false;
    if (!poll)
        return ((InputDeviceCalls_402380 *)device)->Unacquire() >= 0;
    long hr = ((InputDeviceCalls_402380 *)device)->Acquire();
    while (hr == 0x8007001e)
        hr = ((InputDeviceCalls_402380 *)device)->Acquire();
    return hr >= 0;
}
KEEP_METHOD(unsigned char, Device_402220, FUN_402380, (bool))

static __forceinline int AxisValue_402fe0(const JoyState_402640 *s, int i)
{
    switch (i)
    {
    case 0:
        return s->lX;
    case 1:
        return s->lY;
    case 2:
        return s->lZ;
    case 3:
        return s->lRx;
    case 4:
        return s->lRy;
    case 5:
        return s->lRz;
    case 6:
        return s->slider[0];
    case 7:
        return s->slider[1];
    }
    return 0;
}

int FUN_402fe0(const JoyState_402640 *s, int action, Joystick_402640 *j)
{
    int axis = j->map[action];
    int v = AxisValue_402fe0(s, axis);
    float lo = (float)j->range[axis].min;
    float t = 0.5f;
    if (v)
        t = (v - lo) / (j->range[axis].max - lo);
    return (int)(t * 65535.0f - 32768.0f);
}

void Joystick_402640::FUN_403080()
{
    memset(s1, 0, sizeof(s1));
    memset(s2, 0, sizeof(s2));
    memset(&state, 0, sizeof(state));
    b1d0 = 1;
}
KEEP_METHOD(void, Joystick_402640, FUN_403080, ())

bool Keyboard_403660::FUN_403c60(int a, int b, int c)
{
    return false;
}
KEEP_METHOD(bool, Keyboard_403660, FUN_403c60, (int, int, int))

struct VCalls_4030c0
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
    virtual int DefaultAxis();
};

static __forceinline int Value_4030c0(const int *s, int i)
{
    switch (i)
    {
    case 0:
        return s[0];
    case 1:
        return s[1];
    case 2:
        return s[2];
    case 3:
        return s[3];
    case 4:
        return s[4];
    case 5:
        return s[5];
    case 6:
        return s[6];
    case 7:
        return s[7];
    }
    return 0;
}

static __forceinline void Peak_4030c0(int &peak, int a, int b)
{
    int d = abs(a - b);
    if (d > peak)
        peak = d;
}

static __forceinline void PeakB_4030c0(unsigned char &peak, unsigned char c)
{
    int d = abs(peak - c);
    if (d > peak)
        peak = (unsigned char)d;
}

int Joystick_402640::FUN_4030c0(int axis)
{
    if (b1d0)
    {
        memcpy(s1, s2, sizeof(s1));
        b1d0 = 0;
    }
    Peak_4030c0(state.lX, s1[0], s2[0]);
    Peak_4030c0(state.lY, s1[1], s2[1]);
    Peak_4030c0(state.lZ, s1[2], s2[2]);
    Peak_4030c0(state.lRx, s1[3], s2[3]);
    Peak_4030c0(state.lRy, s1[4], s2[4]);
    Peak_4030c0(state.lRz, s1[5], s2[5]);
    Peak_4030c0(state.slider[0], s1[6], s2[6]);
    Peak_4030c0(state.slider[1], s1[7], s2[7]);
    for (int k = 0; k < 32; k++)
    {
        int d = abs(state.buttons[k] - ((unsigned char *)s2)[0x30 + k]);
        if (d > state.buttons[k])
            state.buttons[k] = (unsigned char)d;
    }
    if (axis != 8)
        return Value_4030c0(s2, axis);
    return Value_4030c0(s2, ((VCalls_4030c0 *)this)->DefaultAxis());
}
KEEP_METHOD(int, Joystick_402640, FUN_4030c0, (int))
