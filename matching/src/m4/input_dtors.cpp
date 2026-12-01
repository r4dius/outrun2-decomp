// flags: /O2 /Ob1 /GL /Gy /arch:SSE /EHsc
// Destructors of the joystick and keyboard input devices: release the
// DirectInput device in the derived and in the base class destructor.
#include "matching.h"

struct Unknown_402780
{
    virtual long __stdcall QueryInterface(const void *, void **);
    virtual unsigned long __stdcall AddRef();
    virtual unsigned long __stdcall Release();
};

extern int g_8606e8;

struct Base_624ad8
{
    virtual ~Base_624ad8();
    virtual void v1();
    virtual void v2();
    virtual bool Release(bool force) = 0;

    char b4;
    char pad5[7];
    Unknown_402780 *device;
};

static inline bool Release_402780(Base_624ad8 *d);

inline Base_624ad8::~Base_624ad8()
{
    {
        if (g_8606e8 && device && Release_402780(this))
        {
            device->Release();
            device = 0;
        }
        b4 = 0;
    }
}

static inline bool Release_402780(Base_624ad8 *d)
{
    return d->Release(false);
}

struct D_402760 : Base_624ad8
{
    ~D_402760();
    bool Release(bool force);
};

D_402760::~D_402760()
{
    if (g_8606e8 && device && Release_402780(this))
    {
        device->Release();
        device = 0;
    }
    b4 = 0;
}

struct D_403690 : Base_624ad8
{
    ~D_403690();
    bool Release(bool force);
};

D_403690::~D_403690()
{
    if (g_8606e8 && device && Release_402780(this))
    {
        device->Release();
        device = 0;
    }
    b4 = 0;
}
