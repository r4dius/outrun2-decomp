// flags: /O2 /Ob1 /GL /Gy /GS
// DirectInput joystick polling (x87, buffer checks).
#include "matching.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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

struct Poll_402900
{
    virtual long __stdcall QueryInterface(const Guid_403de0 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCapabilities(void *);
    virtual long __stdcall EnumObjects(void *, void *, unsigned int);
    virtual long __stdcall GetProperty(const Guid_403de0 &, void *);
    virtual long __stdcall SetProperty(const Guid_403de0 &, const void *);
    virtual long __stdcall Acquire();
    virtual long __stdcall Unacquire();
    virtual long __stdcall GetDeviceState(unsigned int, void *);
    virtual long __stdcall GetDeviceData(unsigned int, void *, unsigned int *, unsigned int);
    virtual long __stdcall SetDataFormat(const void *);
    virtual long __stdcall SetEventNotification(void *);
    virtual long __stdcall SetCooperativeLevel(void *, unsigned int);
    virtual long __stdcall GetObjectInfo(void *, unsigned int, unsigned int);
    virtual long __stdcall GetDeviceInfo(void *);
    virtual long __stdcall RunControlPanel(void *, unsigned int);
    virtual long __stdcall Initialize(void *, unsigned int, const Guid_403de0 &);
    virtual long __stdcall CreateEffect(const Guid_403de0 &, const void *, void **, void *);
    virtual long __stdcall EnumEffects(void *, void *, unsigned int);
    virtual long __stdcall GetEffectInfo(void *, const Guid_403de0 &);
    virtual long __stdcall GetForceFeedbackState(unsigned int *);
    virtual long __stdcall SendForceFeedbackCommand(unsigned int);
    virtual long __stdcall EnumCreatedEffectObjects(void *, void *, unsigned int);
    virtual long __stdcall Escape(void *);
    virtual long __stdcall Poll();
};

struct Calls_402900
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
    virtual bool Open();
};

struct Pad_402900 : Joystick_402640
{
    bool FUN_402900();
};

extern int g_98abc8;
int FUN_402fe0(const JoyState_402640 *s, int action, Joystick_402640 *j);

static inline float Stick_402900(int v)
{
    float f = ((float)v + 0.5f) * 3.05180438e-05f;
    float sign = f >= 0.0f ? 1.0f : -1.0f;
    float t = (fabsf(f) - 0.23999999f) * 1.31578946f;
    if (0.0f > t)
        t = 0.0f;
    return t * sign;
}

// NONMATCHING: register allocation and block order differ (0.77)
bool Pad_402900::FUN_402900()
{
    JoyState_402640 s;
    memset(&s, 0, sizeof(s));
    if (!device && !((Calls_402900 *)this)->Open())
        return false;
    if (!Release(true))
        return false;
    if (((Poll_402900 *)device)->Poll() < 0)
    {
        if (!Release(true))
            return false;
        if (((Poll_402900 *)device)->Poll() < 0)
            return false;
    }
    long hr = ((Poll_402900 *)device)->GetDeviceState(sizeof(s), &s);
    if (hr < 0)
    {
        bool ok;
        do
        {
            if (g_98abc8 > 20)
                return false;
            if (hr == (long)0x8007001e)
            {
                g_98abc8++;
                ok = Release(true);
            }
            else if (hr == (long)0x8007000c)
            {
                g_98abc8++;
                ok = Release(true);
            }
            else
                return false;
        } while (ok);
        return false;
    }
    int i;
    for (i = 0; i < 16; i++)
    {
        b[i] = a[i];
        a[i] = 0;
    }
    f50 = f4c;
    *(JoyState_402640 *)s2 = s;
    f4c = 0;
    for (i = 0; i < 16; i++)
    {
        a[i] = s.buttons[ids[i]];
        if (a[i])
        {
            a[i] = 0xff;
            f4c |= 1 << i;
        }
    }
    unsigned int pov = s.pov[0];
    if (pov == 0)
    {
        f4c |= 0x100;
        a[8] = 0xff;
    }
    else if (pov == 4500)
    {
        f4c |= 0x900;
        a[11] = 0xff;
        a[8] = 0xff;
    }
    else if (pov == 9000)
    {
        f4c |= 0x800;
        a[11] = 0xff;
    }
    else if (pov == 13500)
    {
        f4c |= 0xa00;
        a[11] = 0xff;
        a[9] = 0xff;
    }
    else if (pov == 18000)
    {
        f4c |= 0x200;
        a[9] = 0xff;
    }
    else if (pov == 22500)
    {
        f4c |= 0x600;
        a[10] = 0xff;
        a[9] = 0xff;
    }
    else if (pov == 27000)
    {
        f4c |= 0x400;
        a[10] = 0xff;
    }
    else if (pov == 31500)
    {
        f4c |= 0x500;
        a[10] = 0xff;
        a[8] = 0xff;
    }
    int x = FUN_402fe0(&s, 3, this);
    r1[0] = x;
    int y = FUN_402fe0(&s, 5, this);
    r1[1] = y;
    int z = FUN_402fe0(&s, 6, this);
    r1[2] = z;
    int w = FUN_402fe0(&s, 4, this);
    r1[3] = w;
    float *f = (float *)r2;
    f[0] = Stick_402900(x);
    f[1] = Stick_402900(y);
    f[2] = Stick_402900(z);
    f[3] = Stick_402900(w);
    if (map[2] != 7)
    {
        int v = FUN_402fe0(&s, 2, this);
        if (v < -30)
        {
            a[7] = abs(v) * 255 / 32786;
            a[6] = 0;
            f4c |= 0x80;
        }
        else if (v > 30)
        {
            a[6] = abs(v) * 255 / 32786;
            a[7] = 0;
            f4c |= 0x40;
        }
    }
    if (map[0] != 7)
    {
        int v = FUN_402fe0(&s, 0, this) * 255 / 32786;
        if (v > 30)
        {
            a[7] = v;
            f4c |= 0x80;
        }
    }
    if (map[1] != 7)
    {
        int v = FUN_402fe0(&s, 1, this) * 255 / 32786;
        if (v > 30)
        {
            a[6] = v;
            f4c |= 0x40;
        }
    }
    return true;
}
KEEP_METHOD(bool, Pad_402900, FUN_402900, ())
