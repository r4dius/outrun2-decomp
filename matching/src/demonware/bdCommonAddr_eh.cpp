// flags: /O2 /Ob1 /Gy /EHsc
// DemonWare bdCommonAddr::serialize: the local addresses (padded with empty ones), the public
// address and the NAT type, packed into the fixed serialized size.
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *, ...);
extern bool g_85dea4;

#define BD_ASSERT_MSG(cond, file, line, msg)                                                           \
    do                                                                                                 \
    {                                                                                                  \
        if (!(cond))                                                                                   \
        {                                                                                              \
            bdLogMessage m;                                                                            \
            FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, "dw/err"), "", msg);                      \
        }                                                                                              \
    } while (g_85dea4)

unsigned char FUN_525ad0(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                         const void *data, const unsigned int dataSize);

template <class T>
inline bool appendBasicType(void *buffer, const unsigned int bufferSize, const unsigned int offset, unsigned int &newOffset,
                            const T value)
{
    return FUN_525ad0(buffer, bufferSize, offset, newOffset, &value, sizeof(T)) != 0;
}

struct I_524cf0
{
    unsigned int m_address;

    ~I_524cf0();
};

struct bdInetAddr_524580
{
    bool FUN_524d50() const;
};

class bdAddr
{
public:
    I_524cf0 m_addr;
    unsigned short m_port;

    bdAddr();
    struct bdInetAddr_524580 *FUN_570ac0() const;
    bool FUN_524f00(const bdAddr &other) const;
    bool FUN_524f40(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    const T &operator[](const unsigned int i) const;
    unsigned int getSize() const
    {
        return m_size;
    }
};

class bdCommonAddr
{
public:
    void *m_vtable;
    int m_refCount;
    bdArray<bdAddr> m_localAddrs;
    bdAddr m_publicAddr;
    unsigned int m_hash;
    char pad20[4];
    unsigned char m_natType;

    void serialize(unsigned char buffer[]) const;
    bool FUN_524580(const bdCommonAddr &other) const;
};

void bdCommonAddr::serialize(unsigned char buffer[]) const
{
    unsigned int newOffset = 0;
    bool ok = true;
    bdAddr nullAddr;
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (i < m_localAddrs.getSize())
            ok = ok && m_localAddrs[i].FUN_524f40(buffer, 0x19, newOffset, newOffset);
        else
            ok = ok && nullAddr.FUN_524f40(buffer, 0x19, newOffset, newOffset);
    }
    ok = ok && m_publicAddr.FUN_524f40(buffer, 0x19, newOffset, newOffset);
    ok = ok && appendBasicType(buffer, 0x19, newOffset, newOffset, m_natType);
    BD_ASSERT_MSG(ok && newOffset == 0x19, ".\\bdSocket\\bdCommonAddr.cpp", 0x74, "bdCommonAddr::serialize, wrong size.");
}

void (bdCommonAddr::*keep_dw_ca0)(unsigned char[]) const = &bdCommonAddr::serialize;

bool bdCommonAddr::FUN_524580(const bdCommonAddr &other) const
{
    if (m_hash == other.m_hash)
    {
        const bdAddr &mine = m_publicAddr.FUN_570ac0()->FUN_524d50() ? m_publicAddr : m_localAddrs[0];
        const bdAddr &theirs = other.m_publicAddr.FUN_570ac0()->FUN_524d50() ? other.m_publicAddr : m_localAddrs[0];
        return mine.FUN_524f00(theirs);
    }
    return false;
}

bool (bdCommonAddr::*keep_dw_ca1)(const bdCommonAddr &) const = &bdCommonAddr::FUN_524580;
