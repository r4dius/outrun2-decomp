// flags: /O2 /Ob1 /GL /Gy
// DemonWare: bdAddressMapImpl::addrToCommonAddr.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);

#define BD_LOG(channel, file, line, sub, msg)                                                         \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, msg);                          \
    }

class bdReferencable
{
public:
    virtual ~bdReferencable();
    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    bdReference &operator=(const bdReference &other)
    {
        if (&other != this)
        {
            T *p = m_ptr;
            if (p && --p->m_refCount == 0)
                delete m_ptr;
            m_ptr = other.m_ptr;
            if (m_ptr)
                ++m_ptr->m_refCount;
        }
        return *this;
    }
};

class bdCommonAddr : public bdReferencable
{
};

class bdSecurityID
{
public:
    unsigned char m_id[8];
};

class bdAddrHandle : public bdReferencable
{
public:
    char pad8[0x14 - 8];
    bdReference<bdCommonAddr> m_commonAddr;
    bdSecurityID m_secID;
};

class bdAddressMapImpl
{
public:
    bool addrToCommonAddr(const bdReference<bdAddrHandle> &addrHandle, bdReference<bdCommonAddr> &commonAddr,
                          bdSecurityID &secID) const;
};

bool bdAddressMapImpl::addrToCommonAddr(const bdReference<bdAddrHandle> &addrHandle, bdReference<bdCommonAddr> &commonAddr,
                                        bdSecurityID &secID) const
{
    bool ok = true;
    commonAddr = addrHandle.m_ptr->m_commonAddr;
    secID = addrHandle.m_ptr->m_secID;
    if (!commonAddr.m_ptr)
    {
        BD_LOG("dw/err/", ".\\bdAddressMap.cpp", 0x42, "bdSocket/addrmap", "Failed to get common addr from addr handle.");
        ok = false;
    }
    return ok;
}

bool (bdAddressMapImpl::*keep_dw_n1_0)(const bdReference<bdAddrHandle> &, bdReference<bdCommonAddr> &, bdSecurityID &) const =
    &bdAddressMapImpl::addrToCommonAddr;
