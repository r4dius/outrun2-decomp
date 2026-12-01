// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare bdCommonAddr constructors (local address list + public address + NAT type, or a
// single address used as both), checked and hashed on construction.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);
extern bool g_85dea4;

#define BD_ASSERT_MSG(cond, file, line, function, msg)                                                 \
    do                                                                                                 \
    {                                                                                                  \
        if (!(cond))                                                                                   \
        {                                                                                              \
            bdLogMessage m;                                                                            \
            FUN_523fb0(m.FUN_523e40(file, function, line, "dw/err"), "", msg);                         \
        }                                                                                              \
    } while (g_85dea4)

class bdMemory
{
public:
    static void *operator new(unsigned int size);
    static void operator delete(void *p);
};

#include <new>

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct bdInetAddr_5248e0
{
    bool FUN_524d50() const;
};

struct A_524e80
{
    I_524cf0 m_address;
    unsigned short m_port;

    A_524e80();
    A_524e80(const A_524e80 &other);
    bdInetAddr_5248e0 *FUN_570ac0() const;
    bool FUN_524fa0(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                    unsigned int &newOffset);
};

inline void copyConstruct(A_524e80 *p, const A_524e80 &value)
{
    new (p) A_524e80(value);
}

struct bdAddrArray_5248e0
{
    A_524e80 *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    bdAddrArray_5248e0() : m_data(0), m_capacity(0), m_size(0)
    {
    }
    bdAddrArray_5248e0(const bdAddrArray_5248e0 &a);
    ~bdAddrArray_5248e0();

    void FUN_433a40(A_524e80 *dst, const A_524e80 *src, const unsigned int n);
    A_524e80 *cloneData(const bdAddrArray_5248e0 &a)
    {
        A_524e80 *data = (A_524e80 *)bdMemory::operator new(a.m_capacity * sizeof(A_524e80));
        FUN_433a40(data, a.m_data, a.m_size);
        return data;
    }
    void FUN_524770(const unsigned int n);

    void pushBack(const A_524e80 &value);
};

inline bdAddrArray_5248e0::bdAddrArray_5248e0(const bdAddrArray_5248e0 &a) : m_capacity(a.m_capacity), m_size(a.m_size)
{
    m_data = (A_524e80 *)bdMemory::operator new(a.m_capacity * sizeof(A_524e80));
    FUN_433a40(m_data, a.m_data, a.m_size);
}

__forceinline void bdAddrArray_5248e0::pushBack(const A_524e80 &value)
{
    if (m_size == m_capacity)
        FUN_524770(1);
    A_524e80 *p = &m_data[m_size];
    new (p) A_524e80(value);
    ++m_size;
}

enum bdNATType
{
    BD_NAT_UNKNOWN = 0,
    BD_NAT_OPEN = 1
};

struct C_627ff8
{
    C_627ff8() : m_refCount(0)
    {
    }
    virtual ~C_627ff8();

    int m_refCount;
};

template <class T>
class bdReference
{
public:
    T *m_ptr;

    ~bdReference()
    {
        if (m_ptr && --m_ptr->m_refCount == 0)
            delete m_ptr;
    }
    bool notNull() const
    {
        return m_ptr != 0;
    }
    T *operator->() const
    {
        return m_ptr;
    }
};

unsigned char FUN_525b30(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, void *data, const unsigned int dataSize);

template <class T>
inline bool getBasicType(const void *buffer, const unsigned int bufferSize, const unsigned int offset,
                         unsigned int &newOffset, T &value)
{
    return FUN_525b30(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

struct C_524810 : C_627ff8
{
    C_524810(const bdAddrArray_5248e0 &localAddrs, const A_524e80 &publicAddr, const bdNATType natType);
    C_524810(const A_524e80 &addr);
    virtual ~C_524810();

    void FUN_524610();
    bool FUN_524580(const C_524810 &other) const;
    bool FUN_524b20(bdReference<C_524810> me, const unsigned char *buffer);

    bdAddrArray_5248e0 m_localAddrs;
    A_524e80 m_publicAddr;
    unsigned int m_hash;
    bool m_isLoopback;
    bdNATType m_natType;
};

C_524810::C_524810(const bdAddrArray_5248e0 &localAddrs, const A_524e80 &publicAddr, const bdNATType natType)
    : m_localAddrs(localAddrs), m_publicAddr(publicAddr), m_isLoopback(true), m_natType(natType)
{
    BD_ASSERT_MSG(localAddrs.m_size > 0, ".\\bdSocket\\bdCommonAddr.cpp", 0x22,
                  "__thiscall bdCommonAddr::bdCommonAddr(const class bdArray<class bdAddr> &,const class bdAddr &,const enum bdNATType)",
                  "Too few local addresses!");
    BD_ASSERT_MSG(localAddrs.m_size <= 3, ".\\bdSocket\\bdCommonAddr.cpp", 0x23,
                  "__thiscall bdCommonAddr::bdCommonAddr(const class bdArray<class bdAddr> &,const class bdAddr &,const enum bdNATType)",
                  "Too many local addresses!");
    FUN_524610();
}

C_524810::C_524810(const A_524e80 &addr) : m_publicAddr(addr), m_isLoopback(false), m_natType(BD_NAT_OPEN)
{
    BD_ASSERT_MSG(addr.FUN_570ac0()->FUN_524d50(), ".\\bdSocket\\bdCommonAddr.cpp", 0x41,
                  "__thiscall bdCommonAddr::bdCommonAddr(const class bdAddr &)", "Address not valid!");
    m_localAddrs.pushBack(addr);
    FUN_524610();
}

bool C_524810::FUN_524b20(bdReference<C_524810> me, const unsigned char *buffer)
{
    unsigned int newOffset = 0;
    bool ok = true;
    for (unsigned int i = 0; i < 3; ++i)
    {
        A_524e80 addr;
        ok = ok && addr.FUN_524fa0(buffer, 0x19, newOffset, newOffset);
        if (ok && addr.FUN_570ac0()->FUN_524d50())
            m_localAddrs.pushBack(addr);
    }
    ok = ok && m_publicAddr.FUN_524fa0(buffer, 0x19, newOffset, newOffset);
    char natType = 0;
    ok = ok && getBasicType(buffer, 0x19, newOffset, newOffset, natType);
    if (ok)
    {
        m_natType = (bdNATType)natType;
        FUN_524610();
        if (me.notNull() && me->FUN_524580(*this))
            m_isLoopback = true;
    }
    return ok;
}

void __stdcall FUN_5243f0(A_524e80 *p, const A_524e80 &value)
{
    new (p) A_524e80(value);
}
