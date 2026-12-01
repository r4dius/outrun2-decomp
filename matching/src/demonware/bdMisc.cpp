// flags: /O2 /Ob1 /GL /Gy
// Small DemonWare utility methods (bdUtilities, bdMemory, bdNAT, bdContainers/bdNonce.inl).
#include "matching.h"

class bdLogMessage
{
public:
    char m_buffer[16];

    const char *FUN_523e40(const char *file, const char *function, int line, const char *channel);
};

void FUN_523fb0(const char *, const char *, const char *);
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

// ---------------------------------------------------------------- bdBitOperations

class bdBitOperations
{
public:
    static unsigned int __cdecl highBitNumber(unsigned int x);
};

unsigned int __cdecl bdBitOperations::highBitNumber(unsigned int x)
{
    BD_ASSERT_MSG(x, ".\\bdUtilities\\bdBitOperations.cpp", 0x29,
                  "bdBitOperations::highBitNumber, no bits set, so cannot find highest.");
    unsigned int n = (x & 0xffff0000) ? 16 : 0;
    x >>= n;
    if (x & 0xff00)
    {
        n |= 8;
        x >>= 8;
    }
    if (x & 0xf0)
    {
        n |= 4;
        x >>= 4;
    }
    if (x & 0xc)
    {
        n |= 2;
        x >>= 2;
    }
    return n | (x >> 1);
}

// ---------------------------------------------------------------- bdMallocMemory

void bdFree(void *p);

class bdMallocMemory
{
public:
    struct bdMemoryChainElement
    {
        unsigned short m_magic;
        unsigned int m_size;
        bool m_aligned;
        bdMemoryChainElement *m_prev;
        bdMemoryChainElement *m_next;
    };

    static void *__cdecl allocate(unsigned int size);
    static void *__cdecl alignedAllocate(unsigned int size, unsigned int align);
    static void __cdecl deallocate(void *p);
    static void __cdecl alignedDeallocate(void *p);
    static void *__cdecl reallocate(void *p, unsigned int size);
    static void *__cdecl alignedReallocate(void *p, unsigned int size, unsigned int align);
    static void __cdecl eraseMemory(bdMemoryChainElement *e);
};

extern bdMallocMemory::bdMemoryChainElement *g_85debc;
extern unsigned int g_85dec0;
extern unsigned int g_85dec4;

#define BD_LOG(channel, file, line, sub, msg)                                                         \
    {                                                                                                  \
        bdLogMessage m;                                                                                \
        FUN_523fb0(m.FUN_523e40(file, __FUNCSIG__, line, channel), sub, msg);                          \
    }

void __cdecl bdMallocMemory::alignedDeallocate(void *p)
{
    if (p)
    {
        bdMemoryChainElement *e = (bdMemoryChainElement *)p - 1;
        BD_ASSERT_MSG(e->m_aligned == true, "../bdCore/bdMemory/bdMallocMemory.inl", 0x58,
                      "bdMallocMemory::alignedFree, memory block allocated unaligned but is beign deallocated with bdMallocMemory::alignedFree. Use bdMallocMemory::free instead.");
        eraseMemory(e);
        bdFree(e);
    }
}

void __cdecl bdMallocMemory::eraseMemory(bdMemoryChainElement *e)
{
    if (e->m_magic != 0xbdbd)
        BD_LOG("dw/err/", ".\\bdMemory\\bdMallocMemory.cpp", 0x6a, "mallocmemory", " BD_MEMORY_MAGIC is incorrect.");
    if (e->m_prev)
        e->m_prev->m_next = e->m_next;
    else
        g_85debc = e->m_next;
    if (e->m_next)
        e->m_next->m_prev = e->m_prev;
    g_85dec0 -= e->m_size;
    g_85dec4--;
}

void __cdecl bdMallocMemory::deallocate(void *p)
{
    if (p)
    {
        bdMemoryChainElement *e = (bdMemoryChainElement *)p - 1;
        BD_ASSERT_MSG(!e->m_aligned, "../bdCore/bdMemory/bdMallocMemory.inl", 0x23,
                      "bdMallocMemory::free, memory block allocated as aligned but is beign deallocated with bdMallocMemory::free. Use bdMallocMemory::alignedFree instead.");
        eraseMemory(e);
        bdFree(e);
    }
}

// ---------------------------------------------------------------- bdIPDiscoveryClient

class bdAddr
{
public:
    int m_a;
    int m_b;
};

class bdIPDiscoveryClient
{
public:
    char pad0[0x14];
    bdAddr m_publicAddr;
    bool m_resolved;

    const bdAddr &getPublicAddress() const;
};

const bdAddr &bdIPDiscoveryClient::getPublicAddress() const
{
    BD_ASSERT_MSG(m_resolved, ".\\bdNAT\\bdIPDiscoveryClient.cpp", 0x3d,
                  "bdIPDiscoveryClient::getPublicAddress() called, but address resolution was not successful (or not yet finished).");
    return m_publicAddr;
}

// ---------------------------------------------------------------- bdNonce

template <unsigned int N>
class bdNonce
{
public:
    unsigned char m_data[N];
    bool m_initialised;

    const unsigned char *getData();
};

template <unsigned int N>
const unsigned char *bdNonce<N>::getData()
{
    BD_ASSERT_MSG(m_initialised, "../bdCore/bdContainers/bdNonce.inl", 0x29,
                  "Attempted to retrieve a nonce without initialising it first");
    return m_data;
}

const unsigned char *(bdNonce<16>::*keep_dw_n0)() = &bdNonce<16>::getData;
const bdAddr &(bdIPDiscoveryClient::*keep_dw_ip0)() const = &bdIPDiscoveryClient::getPublicAddress;
void *keep_dw_m0 = (void *)&bdMallocMemory::deallocate;
void *keep_dw_b0 = (void *)&bdBitOperations::highBitNumber;

// ---------------------------------------------------------------- bdGetHostByName

class bdStopwatch
{
public:
    float getElapsedTimeInSeconds();
};

class bdGetHostByName
{
public:
    enum bdStatus
    {
        BD_LOOKUP_UNINITIALIZED,
        BD_LOOKUP_PENDING,
        BD_LOOKUP_FAILED,
        BD_LOOKUP_SUCCEEDED
    };
    char pad0[8];
    bdStopwatch m_timer;
    char pad9[0x18 - 9];
    bdStatus m_status;
    char pad1c[4];
    float m_timeout;

    bdStatus getStatus();
};

bdGetHostByName::bdStatus bdGetHostByName::getStatus()
{
    if (m_status == BD_LOOKUP_PENDING && m_timer.getElapsedTimeInSeconds() > m_timeout)
    {
        BD_LOG("dw/warn/", ".\\bdGetHostByName-win32.cpp", 0x39, "warn", "getHostByName timed out\n");
        m_status = BD_LOOKUP_FAILED;
    }
    return m_status;
}

// ---------------------------------------------------------------- packet sizes

class bdNATTraversalPacket
{
public:
    bool serialize(void *data, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    unsigned int getSize() const;
};

extern unsigned int g_85ebc4;

unsigned int bdNATTraversalPacket::getSize() const
{
    if (!g_85ebc4)
        BD_ASSERT_MSG(serialize(0, 0xffff, 0, g_85ebc4) && g_85ebc4 > 0, ".\\bdNAT\\bdPacket\\bdNATTraversalPacket.cpp", 0x61,
                      "Size estimate failed.");
    return g_85ebc4;
}

class bdDTLSHeader
{
public:
    virtual bool serialize(void *data, const unsigned int size, const unsigned int offset, unsigned int &newOffset) const;
    unsigned int getSerializedSize() const;
};

extern unsigned int g_85ebc8;

unsigned int bdDTLSHeader::getSerializedSize() const
{
    if (!g_85ebc8)
        BD_ASSERT_MSG(serialize(0, 0xffff, 0, g_85ebc8), ".\\bdDTLS\\bdPacket\\bdDTLSHeader.cpp", 0x5c,
                      "Size measurment failed.");
    return g_85ebc8;
}

class bdQosReplyPacket
{
public:
    char pad0[0x1c];
    unsigned int m_serializedSize;

    bool serialize(void *data, const unsigned int size, const unsigned int offset, unsigned int &newOffset);
    unsigned int getSerializedSize();
};

unsigned int bdQosReplyPacket::getSerializedSize()
{
    BD_ASSERT_MSG(serialize(0, 0xffff, 0, m_serializedSize), ".\\bdQoS\\bdPacket\\bdQoSReplyPacket.cpp", 0xce,
                  "Size measurement failed.");
    return m_serializedSize;
}

// ---------------------------------------------------------------- bdStreamSocket

class bdPlatformStreamSocket
{
public:
    static int create();
};

class bdStreamSocket
{
public:
    char pad0[4];
    int m_handle;

    bool create();
};

bool bdStreamSocket::create()
{
    BD_ASSERT_MSG(m_handle == -1, ".\\bdSocket\\bdStreamSocket.cpp", 0x1c, "bdStreamSocket::create(), already created.");
    m_handle = bdPlatformStreamSocket::create();
    return m_handle != -1;
}

// ---------------------------------------------------------------- bdNetImpl

class bdStreamStore
{
public:
    void flushAll();
};

class bdConnectionStore
{
public:
    bool flushAll();
};

class bdNetImpl
{
public:
    char pad0[0x4c];
    bdConnectionStore *m_connectionStore;
    char pad50[0x5c - 0x50];
    bdStreamStore m_streamStore;
    char pad5d[0xa0 - 0x5d];
    int m_status;

    void sendAll();
};

void bdNetImpl::sendAll()
{
    BD_ASSERT_MSG(m_status == 2, ".\\bdNet.cpp", 0x14d, "bdNetImpl::sendAll: not ready to send");
    m_streamStore.flushAll();
    m_connectionStore->flushAll();
}

void *keep_dw_m1 = (void *)&bdMallocMemory::alignedDeallocate;
void *keep_dw_m2 = (void *)&bdMallocMemory::eraseMemory;
bdGetHostByName::bdStatus (bdGetHostByName::*keep_dw_g0)() = &bdGetHostByName::getStatus;
unsigned int (bdNATTraversalPacket::*keep_dw_p0)() const = &bdNATTraversalPacket::getSize;
unsigned int (bdDTLSHeader::*keep_dw_p1)() const = &bdDTLSHeader::getSerializedSize;
unsigned int (bdQosReplyPacket::*keep_dw_p2)() = &bdQosReplyPacket::getSerializedSize;
bool (bdStreamSocket::*keep_dw_s0)() = &bdStreamSocket::create;
void (bdNetImpl::*keep_dw_ni0)() = &bdNetImpl::sendAll;

// ---------------------------------------------------------------- bdCore::init

void FUN_523170(void *(__cdecl *f)(unsigned int));
void FUN_5231a0(void *(__cdecl *f)(unsigned int, unsigned int));
void FUN_523180(void(__cdecl *f)(void *));
void FUN_5231b0(void(__cdecl *f)(void *));
void FUN_523190(void *(__cdecl *f)(void *, unsigned int));
void FUN_5231c0(void *(__cdecl *f)(void *, unsigned int, unsigned int));
extern bool g_85deb4;

class bdCore
{
public:
    static void __cdecl init(const bool useMallocMemory);
};

void __cdecl bdCore::init(const bool useMallocMemory)
{
    if (!g_85deb4)
    {
        if (useMallocMemory)
        {
            FUN_523170(bdMallocMemory::allocate);
            FUN_5231a0(bdMallocMemory::alignedAllocate);
            FUN_523180(bdMallocMemory::deallocate);
            FUN_5231b0(bdMallocMemory::alignedDeallocate);
            FUN_523190(bdMallocMemory::reallocate);
            FUN_5231c0(bdMallocMemory::alignedReallocate);
        }
        g_85deb4 = true;
    }
    else
        BD_LOG("dw/warn/", ".\\bdCore.cpp", 0x3b, "core", "init() has been called twice without an intermediate quit()");
}

void *keep_dw_core0 = (void *)&bdCore::init;
