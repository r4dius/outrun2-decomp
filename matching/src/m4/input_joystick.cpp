// flags: /O2 /Ob1 /GL /Gy /arch:SSE /GS
// DirectInput joystick device creation.
#include "matching.h"

struct Guid_402e40
{
    unsigned int d1;
    unsigned short d2;
    unsigned short d3;
    unsigned char d4[8];
};

struct DevInstance_402e40
{
    unsigned int dwSize;
    char rest[0x240];
};

struct DevCaps_402e40
{
    unsigned int dwSize;
    char rest[0x28];
};

typedef int(__stdcall *EnumObjectsCb_402e40)(const void *, void *);

struct InputDevice_402e40
{
    virtual long __stdcall QueryInterface(const Guid_402e40 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall GetCapabilities(DevCaps_402e40 *);
    virtual long __stdcall EnumObjects(EnumObjectsCb_402e40, void *, unsigned int);
    virtual long __stdcall GetProperty(const Guid_402e40 &, void *);
    virtual long __stdcall SetProperty(const Guid_402e40 &, const void *);
    virtual long __stdcall Acquire();
    virtual long __stdcall Unacquire();
    virtual long __stdcall GetDeviceState(unsigned int, void *);
    virtual long __stdcall GetDeviceData(unsigned int, void *, unsigned int *, unsigned int);
    virtual long __stdcall SetDataFormat(const void *);
    virtual long __stdcall SetEventNotification(void *);
    virtual long __stdcall SetCooperativeLevel(void *, unsigned int);
    virtual long __stdcall GetObjectInfo(void *, unsigned int, unsigned int);
    virtual long __stdcall GetDeviceInfo(DevInstance_402e40 *);
};

struct DirectInput_402e40
{
    virtual long __stdcall QueryInterface(const Guid_402e40 &, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
    virtual long __stdcall CreateDevice(const Guid_402e40 &, InputDevice_402e40 **, void *);
};

extern DirectInput_402e40 *g_8606e8_di;
extern void *g_8a8c88;
extern const char g_59650c[];
int __stdcall FUN_402f80(const void *, void *);

struct Settings_402820
{
    int v[7];
};

struct Joystick_402e40
{
    virtual void v0();
    char b4;
    char pad5[3];
    long hr;
    InputDevice_402e40 *device;
    DevCaps_402e40 caps;
    Guid_402e40 guid;
    char pad4c[8];
    Settings_402820 settings;
    int map[16];

    bool FUN_402e40(Guid_402e40 guid);
    bool FUN_402820(Guid_402e40 guid, const int *map, const Settings_402820 *settings);
    bool FUN_4028d0();
};

bool Joystick_402e40::FUN_402e40(Guid_402e40 g)
{
    DevInstance_402e40 inst;
    if (device)
    {
        hr = device->Unacquire();
        hr = device->Release();
        if (hr >= 0)
            device = 0;
    }
    if (!g_8606e8_di)
        return false;
    hr = g_8606e8_di->CreateDevice(g, &device, 0);
    if (hr < 0)
        return false;
    guid = g;
    inst.dwSize = 0x244;
    hr = device->GetDeviceInfo(&inst);
    if (hr < 0)
        return false;
    hr = device->SetDataFormat(g_59650c);
    if (hr < 0)
        return false;
    hr = device->SetCooperativeLevel(g_8a8c88, 5);
    if (hr < 0)
        return false;
    caps.dwSize = 0x2c;
    hr = device->GetCapabilities(&caps);
    if (hr < 0)
        return false;
    hr = device->EnumObjects(FUN_402f80, this, 3);
    if (hr < 0)
        return false;
    return true;
}

bool Joystick_402e40::FUN_402820(Guid_402e40 g, const int *m, const Settings_402820 *s)
{
    if (!FUN_402e40(g))
        return false;
    for (int i = 0; i < 16; i++)
    {
        if (m)
            map[i] = m[i];
    }
    if (s)
        settings = *s;
    return true;
}

bool Joystick_402e40::FUN_4028d0()
{
    return FUN_402e40(guid);
}

KEEP_METHOD(bool, Joystick_402e40, FUN_402820, (Guid_402e40, const int *, const Settings_402820 *))
KEEP_METHOD(bool, Joystick_402e40, FUN_4028d0, ())
