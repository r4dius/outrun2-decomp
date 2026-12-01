// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare bdSocketRouter NAT address discovery callbacks.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

class bdCommonAddr
{
public:
    virtual ~bdCommonAddr();

    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    bdReference(const bdReference &other);
    ~bdReference()
    {
        if (m_ptr && --m_ptr->m_refCount == 0)
            delete m_ptr;
    }
};

struct Map_5682f0
{
    bool FUN_5682f0(const bdReference<bdCommonAddr> &key);
};

class bdSocketRouter
{
public:
    char pad0[0xf8];
    Map_5682f0 m_pendingLookups;

    void onNATAddrDiscoveryFailed(bdReference<bdCommonAddr> addr);
};

void bdSocketRouter::onNATAddrDiscoveryFailed(bdReference<bdCommonAddr> addr)
{
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdSocketRouter.cpp", __FUNCSIG__, 0x15e, "dw/info/"), "bdSocket/socket", "Address lookup failed");
    }
    if (!m_pendingLookups.FUN_5682f0(addr))
    {
        bdLogMessage m;
        FUN_523fb0(m.FUN_523e40(".\\bdSocketRouter.cpp", __FUNCSIG__, 0x162, "dw/err/"), "bdSocket/socket", "address lookup failed.");
    }
}
