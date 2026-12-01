// flags: /O2 /Ob1 /Gy /GS /EHsc
// DemonWare bdCommonAddr::calculateHash: the Tiger hash of the main address (stack buffers, security
// cookie).
#include "matching.h"

class bdLogMessage
{
public:
    int m_buffer[4];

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

struct bdInetAddr_524610
{
    bool FUN_524d50();
};

class bdAddr
{
public:
    I_524cf0 m_addr;
    unsigned short m_port;

    bdAddr();
    bdInetAddr_524610 *FUN_570ac0();
    unsigned char FUN_524f40(void *buffer, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
};

template <class T>
class bdArray
{
public:
    T *m_data;
    unsigned int m_capacity;
    unsigned int m_size;

    const T &operator[](const unsigned int i) const;
    T &operator[](const unsigned int i);
    unsigned int getSize() const
    {
        return m_size;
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

class bdHashTiger192
{
public:
    bdHashTiger192();
    virtual ~bdHashTiger192();
    bool hash(const unsigned char *data, const unsigned int length, unsigned char *result, unsigned int &resultSize);
};

class bdCommonAddr
{
public:
    void *m_vtable;
    int m_refCount;
    bdArray<bdAddr> m_localAddrs;
    bdAddr m_publicAddr;
    unsigned int m_hash;

    void calculateHash();
};

void bdCommonAddr::calculateHash()
{
    unsigned char hashBuffer[0x18];
    unsigned char buffer[6];
    bdAddr addr;
    if (m_publicAddr.FUN_570ac0()->FUN_524d50())
        addr = m_publicAddr;
    else
        addr = m_localAddrs[0];
    unsigned int newOffset = 0;
    const bool ok = addr.FUN_524f40(buffer, sizeof(buffer), 0, newOffset) != 0;
    BD_ASSERT_MSG(ok, ".\\bdSocket\\bdCommonAddr.cpp", 0x109, "Failed to serialize address.");
    unsigned int hashSize = sizeof(hashBuffer);
    bdHashTiger192 tiger;
    tiger.hash(buffer, sizeof(buffer), hashBuffer, hashSize);
    if (ok)
    {
        unsigned int *hash = &m_hash;
        FUN_525b30(hashBuffer, sizeof(hashBuffer), 0, newOffset, hash, 4);
    }
}

void (bdCommonAddr::*keep_dw_cg0)() = &bdCommonAddr::calculateHash;
